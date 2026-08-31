#include "pdfservice.h"

#include "entities/cours.h"
#include "entities/salle.h"

#include <QAbstractTextDocumentLayout>
#include <QDateTime>
#include <QFileInfo>
#include <QFont>
#include <QFontMetrics>
#include <QPageLayout>
#include <QPageSize>
#include <QPainter>
#include <QPdfWriter>
#include <QRegularExpression>
#include <QSaveFile>
#include <QTextDocument>

#include <algorithm>

namespace {
constexpr int kPdfResolution = 144;
constexpr qreal kHeaderHeight = 116.0;
constexpr qreal kFooterHeight = 34.0;
constexpr qreal kContentGap = 18.0;

QString escaped(const QString &value)
{
    const QString cleaned = value.trimmed();
    return cleaned.isEmpty()
               ? QStringLiteral("<span class=\"empty\">Non renseigné</span>")
               : cleaned.toHtmlEscaped().replace(QStringLiteral("\n"),
                                                  QStringLiteral("<br>"));
}

QString labeledRow(const QString &label, const QString &value)
{
    return QStringLiteral(
               "<tr><td class=\"label\">%1</td><td class=\"value\">%2</td></tr>")
        .arg(label.toHtmlEscaped(), escaped(value));
}

QString section(const QString &title, const QString &rows)
{
    return QStringLiteral(
               "<div class=\"section-title\">%1</div>"
               "<table cellspacing=\"0\" cellpadding=\"0\">%2</table>")
        .arg(title.toHtmlEscaped(), rows);
}

QString levelLabel(const QString &level)
{
    if (level == QStringLiteral("DEBUTANT")) {
        return QStringLiteral("Débutant");
    }
    if (level == QStringLiteral("INTERMEDIAIRE")) {
        return QStringLiteral("Intermédiaire");
    }
    if (level == QStringLiteral("AVANCE")) {
        return QStringLiteral("Avancé");
    }
    return level;
}

QString roomTypeLabel(const QString &type)
{
    if (type == QStringLiteral("CLASSE")) {
        return QStringLiteral("Salle de classe");
    }
    if (type == QStringLiteral("INFORMATIQUE")) {
        return QStringLiteral("Salle informatique");
    }
    if (type == QStringLiteral("LABORATOIRE")) {
        return QStringLiteral("Laboratoire");
    }
    if (type == QStringLiteral("CONFERENCE")) {
        return QStringLiteral("Salle de conférence");
    }
    return type;
}

QString roomStatusLabel(const QString &status)
{
    if (status == QStringLiteral("AVAILABLE")) {
        return QStringLiteral("Disponible");
    }
    if (status == QStringLiteral("MAINTENANCE")) {
        return QStringLiteral("En maintenance");
    }
    if (status == QStringLiteral("INACTIVE")) {
        return QStringLiteral("Inactive");
    }
    return status;
}

QString documentHtml(const QString &lead,
                     const QString &sections)
{
    return QStringLiteral(
               "<!DOCTYPE html><html><head><meta charset=\"utf-8\">"
               "<style>"
               "body { color: #0f172a; font-family: 'Segoe UI'; font-size: 15px; "
               "line-height: 1.35; }"
               ".lead { color: #334155; background-color: #eff6ff; "
               "border-left: 5px solid #2563eb; padding: 12px 14px; "
               "margin: 0 0 18px 0; }"
               ".section-title { color: #1e3a8a; font-size: 17px; font-weight: 700; "
               "margin: 16px 0 7px 0; padding-bottom: 5px; "
               "border-bottom: 2px solid #bfdbfe; }"
               "table { width: 100%; border-collapse: collapse; margin-bottom: 7px; }"
               "td { border-bottom: 1px solid #e2e8f0; padding: 9px 8px; "
               "vertical-align: top; word-wrap: break-word; }"
               ".label { width: 31%; color: #475569; font-weight: 600; "
               "background-color: #f8fafc; }"
               ".value { color: #0f172a; }"
               ".empty { color: #94a3b8; font-style: italic; }"
               "</style></head><body><div class=\"lead\">%1</div>%2</body></html>")
        .arg(escaped(lead), sections);
}

void drawHeader(QPainter &painter,
                const QRectF &pageRect,
                const QString &reportTitle,
                const QString &subject)
{
    const QRectF headerRect(pageRect.left(), pageRect.top(),
                            pageRect.width(), kHeaderHeight);
    painter.fillRect(headerRect, QColor(QStringLiteral("#1d4ed8")));

    painter.setPen(Qt::white);
    QFont brandFont(QStringLiteral("Segoe UI"), 19, QFont::Bold);
    painter.setFont(brandFont);
    painter.drawText(headerRect.adjusted(24, 17, -24, -54),
                     Qt::AlignLeft | Qt::AlignVCenter,
                     QStringLiteral("CentreFormation"));

    QFont titleFont(QStringLiteral("Segoe UI"), 12, QFont::DemiBold);
    painter.setFont(titleFont);
    painter.drawText(headerRect.adjusted(24, 54, -24, -31),
                     Qt::AlignLeft | Qt::AlignVCenter,
                     reportTitle);

    QFont subjectFont(QStringLiteral("Segoe UI"), 9);
    painter.setFont(subjectFont);
    const QString elidedSubject = QFontMetrics(subjectFont).elidedText(
        subject, Qt::ElideRight, qRound(pageRect.width() - 48));
    painter.setPen(QColor(QStringLiteral("#dbeafe")));
    painter.drawText(headerRect.adjusted(24, 79, -24, -10),
                     Qt::AlignLeft | Qt::AlignVCenter,
                     elidedSubject);
}

void drawFooter(QPainter &painter,
                const QRectF &pageRect,
                int pageNumber,
                int pageCount)
{
    const qreal footerTop = pageRect.bottom() - kFooterHeight;
    painter.setPen(QPen(QColor(QStringLiteral("#cbd5e1")), 1));
    painter.drawLine(QPointF(pageRect.left(), footerTop),
                     QPointF(pageRect.right(), footerTop));

    QFont footerFont(QStringLiteral("Segoe UI"), 8);
    painter.setFont(footerFont);
    painter.setPen(QColor(QStringLiteral("#64748b")));
    const QRectF footerRect(pageRect.left(), footerTop + 5,
                            pageRect.width(), kFooterHeight - 5);
    painter.drawText(footerRect,
                     Qt::AlignLeft | Qt::AlignVCenter,
                     QStringLiteral("CentreFormation - Document PDF personnalisé"));
    painter.drawText(footerRect,
                     Qt::AlignRight | Qt::AlignVCenter,
                     QStringLiteral("Page %1 / %2").arg(pageNumber).arg(pageCount));
}

bool writePdf(const QString &filePath,
              const QString &reportTitle,
              const QString &subject,
              const QString &html,
              QString *errorMessage)
{
    if (errorMessage) {
        errorMessage->clear();
    }
    if (filePath.trimmed().isEmpty()) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("Le chemin du fichier PDF est vide.");
        }
        return false;
    }

    QSaveFile output(filePath);
    if (!output.open(QIODevice::WriteOnly)) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("Impossible de créer le fichier PDF : %1")
                                .arg(output.errorString());
        }
        return false;
    }

    bool painted = false;
    {
        QPdfWriter writer(&output);
        writer.setResolution(kPdfResolution);
        writer.setPageSize(QPageSize(QPageSize::A4));
        writer.setPageOrientation(QPageLayout::Portrait);
        writer.setPageMargins(QMarginsF(15, 15, 15, 15), QPageLayout::Millimeter);
        writer.setTitle(reportTitle + QStringLiteral(" - ") + subject);
        writer.setCreator(QStringLiteral("CentreFormation"));

        QPainter painter;
        if (!painter.begin(&writer)) {
            if (errorMessage) {
                *errorMessage = QStringLiteral("Le moteur PDF Qt n'a pas pu être initialisé.");
            }
            output.cancelWriting();
            return false;
        }

        const QRectF pageRect(writer.pageLayout().paintRectPixels(kPdfResolution));
        const QRectF bodyRect(pageRect.left(),
                              pageRect.top() + kHeaderHeight + kContentGap,
                              pageRect.width(),
                              pageRect.height() - kHeaderHeight - kFooterHeight
                                  - (2 * kContentGap));

        QTextDocument document;
        document.setDefaultFont(QFont(QStringLiteral("Segoe UI"), 10));
        document.setDocumentMargin(0);
        document.setPageSize(bodyRect.size());
        document.setHtml(html);
        const int pageCount = std::max(1, document.pageCount());

        for (int pageIndex = 0; pageIndex < pageCount; ++pageIndex) {
            if (pageIndex > 0 && !writer.newPage()) {
                if (errorMessage) {
                    *errorMessage = QStringLiteral(
                        "Impossible d'ajouter une page au document PDF.");
                }
                painter.end();
                output.cancelWriting();
                return false;
            }

            drawHeader(painter, pageRect, reportTitle, subject);

            painter.save();
            painter.translate(bodyRect.left(),
                              bodyRect.top() - (pageIndex * bodyRect.height()));
            const QRectF documentPageRect(0,
                                          pageIndex * bodyRect.height(),
                                          bodyRect.width(),
                                          bodyRect.height());
            painter.setClipRect(documentPageRect);
            document.drawContents(&painter, documentPageRect);
            painter.restore();

            drawFooter(painter, pageRect, pageIndex + 1, pageCount);
        }

        painted = painter.end();
    }

    if (!painted) {
        output.cancelWriting();
        if (errorMessage) {
            *errorMessage = QStringLiteral("Le contenu du PDF n'a pas pu être finalisé.");
        }
        return false;
    }
    if (!output.commit()) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("Impossible d'enregistrer le fichier PDF : %1")
                                .arg(output.errorString());
        }
        return false;
    }

    const QFileInfo result(filePath);
    if (!result.exists() || result.size() <= 0) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("Le fichier PDF généré est vide ou inaccessible.");
        }
        return false;
    }
    return true;
}
}

QString PdfService::nomFichierCours(const Cours &cours)
{
    return QStringLiteral("Cours_%1.pdf")
        .arg(nettoyerNomFichier(cours.titre(),
                               QStringLiteral("%1").arg(cours.idCours())));
}

QString PdfService::nomFichierSalle(const Salle &salle)
{
    return QStringLiteral("Salle_%1.pdf")
        .arg(nettoyerNomFichier(salle.nom(),
                               QStringLiteral("%1").arg(salle.idSalle())));
}

bool PdfService::genererFicheCours(const Cours &cours,
                                   const QString &filePath,
                                   QString *errorMessage)
{
    QString sections;
    sections += section(
        QStringLiteral("Identification"),
        labeledRow(QStringLiteral("ID_COURS"), QString::number(cours.idCours()))
            + labeledRow(QStringLiteral("Titre"), cours.titre())
            + labeledRow(QStringLiteral("Niveau"), levelLabel(cours.niveau())));
    sections += section(
        QStringLiteral("Planification"),
        labeledRow(QStringLiteral("Date de début"),
                   cours.dateDebut().toString(QStringLiteral("dd/MM/yyyy")))
            + labeledRow(QStringLiteral("Date de fin"),
                         cours.dateFin().toString(QStringLiteral("dd/MM/yyyy")))
            + labeledRow(QStringLiteral("Heure de début"),
                         cours.heureDebut().toString(QStringLiteral("HH:mm")))
            + labeledRow(QStringLiteral("Heure de fin"),
                         cours.heureFin().toString(QStringLiteral("HH:mm"))));
    sections += section(
        QStringLiteral("Organisation"),
        labeledRow(QStringLiteral("Nombre de stagiaires"),
                   QString::number(cours.nombreStagiaires()))
            + labeledRow(QStringLiteral("Salle"), cours.salleNom())
            + labeledRow(QStringLiteral("ID_SALLE"), QString::number(cours.idSalle())));
    sections += section(
        QStringLiteral("Description"),
        labeledRow(QStringLiteral("Objectifs et contenu"), cours.description()));
    sections += section(
        QStringLiteral("Informations du document"),
        labeledRow(QStringLiteral("Généré le"),
                   QDateTime::currentDateTime().toString(
                       QStringLiteral("dd/MM/yyyy 'à' HH:mm:ss"))));

    return writePdf(filePath,
                    QStringLiteral("Fiche de cours"),
                    cours.titre(),
                    documentHtml(
                        QStringLiteral("Document personnalisé du cours « %1 ».")
                            .arg(cours.titre()),
                        sections),
                    errorMessage);
}

bool PdfService::genererFicheSalle(const Salle &salle,
                                   const QString &filePath,
                                   QString *errorMessage)
{
    QString sections;
    sections += section(
        QStringLiteral("Identification"),
        labeledRow(QStringLiteral("ID_SALLE"), QString::number(salle.idSalle()))
            + labeledRow(QStringLiteral("Nom"), salle.nom())
            + labeledRow(QStringLiteral("Type"), roomTypeLabel(salle.typeSalle())));
    sections += section(
        QStringLiteral("Caractéristiques"),
        labeledRow(QStringLiteral("Capacité"),
                   QStringLiteral("%1 place(s)").arg(salle.capacite()))
            + labeledRow(QStringLiteral("Étage"), QString::number(salle.etage()))
            + labeledRow(QStringLiteral("Statut"), roomStatusLabel(salle.statut())));
    sections += section(
        QStringLiteral("Équipement"),
        labeledRow(QStringLiteral("Détails"), salle.equipement()));
    sections += section(
        QStringLiteral("Informations du document"),
        labeledRow(QStringLiteral("Généré le"),
                   QDateTime::currentDateTime().toString(
                       QStringLiteral("dd/MM/yyyy 'à' HH:mm:ss"))));

    return writePdf(filePath,
                    QStringLiteral("Fiche de salle"),
                    salle.nom(),
                    documentHtml(
                        QStringLiteral("Document personnalisé de la salle « %1 ».")
                            .arg(salle.nom()),
                        sections),
                    errorMessage);
}

QString PdfService::nettoyerNomFichier(const QString &value,
                                       const QString &fallback)
{
    QString result = value.trimmed();
    result.replace(QRegularExpression(
                       QStringLiteral(R"([<>:"/\\|?*\x00-\x1F])")),
                   QStringLiteral("_"));
    result.replace(QRegularExpression(QStringLiteral("\\s+")), QStringLiteral("_"));
    result.replace(QRegularExpression(QStringLiteral("_+")), QStringLiteral("_"));
    result.remove(QRegularExpression(QStringLiteral("[. ]+$")));
    result = result.left(80);
    if (result.isEmpty()) {
        result = fallback;
    }
    return result;
}
