#ifndef PDFSERVICE_H
#define PDFSERVICE_H

#include <QString>

class Cours;
class Salle;

class PdfService final
{
public:
    PdfService() = delete;

    static QString nomFichierCours(const Cours &cours);
    static QString nomFichierSalle(const Salle &salle);

    static bool genererFicheCours(const Cours &cours,
                                  const QString &filePath,
                                  QString *errorMessage = nullptr);
    static bool genererFicheSalle(const Salle &salle,
                                  const QString &filePath,
                                  QString *errorMessage = nullptr);

private:
    static QString nettoyerNomFichier(const QString &value,
                                      const QString &fallback);
};

#endif // PDFSERVICE_H
