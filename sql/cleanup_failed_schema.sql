-- WARNING: This script permanently removes COURS, SALLE, and their data.
-- Use it only to clean a failed/partial schema installation.
-- Execute it while connected as TRAINING_CENTER to FREEPDB1.
SET SQLBLANKLINES ON
SET SERVEROUTPUT ON
WHENEVER SQLERROR EXIT SQL.SQLCODE ROLLBACK

BEGIN
    EXECUTE IMMEDIATE 'DROP TABLE COURS CASCADE CONSTRAINTS PURGE';
    DBMS_OUTPUT.PUT_LINE('Table COURS supprimee.');
EXCEPTION
    WHEN OTHERS THEN
        IF SQLCODE = -942 THEN
            DBMS_OUTPUT.PUT_LINE('Table COURS absente : aucune suppression necessaire.');
        ELSE
            RAISE;
        END IF;
END;
/

BEGIN
    EXECUTE IMMEDIATE 'DROP TABLE SALLE CASCADE CONSTRAINTS PURGE';
    DBMS_OUTPUT.PUT_LINE('Table SALLE supprimee.');
EXCEPTION
    WHEN OTHERS THEN
        IF SQLCODE = -942 THEN
            DBMS_OUTPUT.PUT_LINE('Table SALLE absente : aucune suppression necessaire.');
        ELSE
            RAISE;
        END IF;
END;
/

PROMPT Nettoyage du schema partiel termine.
