#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_NAZIV 64
#define MAX_LINE 256
#define DATE_LEN 11 /* "YYYY-MM-DD" + '\0' */

/* ---------- strukture ---------- */

typedef struct artikl* ArtiklPos;
typedef struct artikl {
    char naziv[MAX_NAZIV];
    int kolicina;
    double cijena; /* cijena po komadu */
    ArtiklPos next;
} Artikl;

typedef struct racun* RacunPos;
typedef struct racun {
    char datum[DATE_LEN];   /* YYYY-MM-DD -> strcmp daje kronoloski poredak */
    Artikl artikliHead;     /* head (sentinel) cvor liste artikala */
    RacunPos next;
} Racun;

/* ---------- artikli ---------- */

ArtiklPos noviArtikl(const char* naziv, int kolicina, double cijena)
{
    ArtiklPos a = (ArtiklPos)malloc(sizeof(Artikl));
    if (!a) {
        printf("Greska pri alokaciji memorije!\n");
        return NULL;
    }
    strncpy(a->naziv, naziv, MAX_NAZIV - 1);
    a->naziv[MAX_NAZIV - 1] = '\0';
    a->kolicina = kolicina;
    a->cijena = cijena;
    a->next = NULL;
    return a;
}

/* sortirani unos po nazivu artikla */
int unesiArtiklSortirano(ArtiklPos head, ArtiklPos novi)
{
    ArtiklPos p = head;
    while (p->next != NULL && strcmp(p->next->naziv, novi->naziv) < 0)
        p = p->next;

    novi->next = p->next;
    p->next = novi;
    return 0;
}

/* ---------- racuni ---------- */

RacunPos noviRacun(const char* datum)
{
    RacunPos r = (RacunPos)malloc(sizeof(Racun));
    if (!r) {
        printf("Greska pri alokaciji memorije!\n");
        return NULL;
    }
    strncpy(r->datum, datum, DATE_LEN - 1);
    r->datum[DATE_LEN - 1] = '\0';
    r->artikliHead.next = NULL;
    r->next = NULL;
    return r;
}

/* sortirani unos po datumu (racuni s istim datumom idu jedan iza drugog) */
int unesiRacunSortirano(RacunPos head, RacunPos novi)
{
    RacunPos p = head;
    while (p->next != NULL && strcmp(p->next->datum, novi->datum) <= 0)
        p = p->next;

    novi->next = p->next;
    p->next = novi;
    return 0;
}

/* cita jednu datoteku racuna i ubacuje racun u listu */
int procitajRacun(RacunPos head, const char* imeDatoteke)
{
    FILE* f = fopen(imeDatoteke, "r");
    char line[MAX_LINE];
    char datum[DATE_LEN];
    RacunPos r = NULL;

    if (!f) {
        printf("Ne mogu otvoriti datoteku '%s'\n", imeDatoteke);
        return -1;
    }

    /* prvi red: datum */
    if (!fgets(line, MAX_LINE, f) || sscanf(line, "%10s", datum) != 1) {
        printf("Datoteka '%s' nema ispravan datum.\n", imeDatoteke);
        fclose(f);
        return -1;
    }

    r = noviRacun(datum);
    if (!r) {
        fclose(f);
        return -1;
    }

    /* ostali redovi: naziv, kolicina, cijena */
    while (fgets(line, MAX_LINE, f)) {
        char naziv[MAX_NAZIV];
        int kolicina;
        double cijena;
        ArtiklPos a = NULL;

        if (sscanf(line, " %63[^,], %d, %lf", naziv, &kolicina, &cijena) != 3)
            continue; /* preskoci prazne/neispravne redove */

        a = noviArtikl(naziv, kolicina, cijena);
        if (!a) {
            fclose(f);
            return -1;
        }
        unesiArtiklSortirano(&r->artikliHead, a);
    }

    fclose(f);
    unesiRacunSortirano(head, r);
    return 0;
}

/* cita racuni.txt - u svakom redu je ime jedne datoteke racuna */
int procitajSveRacune(RacunPos head, const char* imeDatoteke)
{
    FILE* f = fopen(imeDatoteke, "r");
    char ime[MAX_LINE];

    if (!f) {
        printf("Ne mogu otvoriti datoteku '%s'\n", imeDatoteke);
        return -1;
    }

    while (fscanf(f, " %255s", ime) == 1)
        procitajRacun(head, ime);

    fclose(f);
    return 0;
}

/* ---------- ispis ---------- */

void ispisiSve(RacunPos head)
{
    RacunPos r = head->next;
    while (r != NULL) {
        ArtiklPos a = r->artikliHead.next;
        printf("Racun %s\n", r->datum);
        while (a != NULL) {
            printf("\t%-15s %4d x %8.2f\n", a->naziv, a->kolicina, a->cijena);
            a = a->next;
        }
        r = r->next;
    }
}

/* ---------- upit ---------- */

int upit(RacunPos head, const char* naziv, const char* od, const char* doDatuma,
         int* ukKolicina, double* ukNovac)
{
    RacunPos r = head->next;
    *ukKolicina = 0;
    *ukNovac = 0.0;

    /* preskoci racune prije pocetnog datuma */
    while (r != NULL && strcmp(r->datum, od) < 0)
        r = r->next;

    /* lista je sortirana po datumu -> stani cim prijedemo krajnji datum */
    while (r != NULL && strcmp(r->datum, doDatuma) <= 0) {
        ArtiklPos a = r->artikliHead.next;

        /* lista artikala je sortirana po nazivu -> stani cim prijedemo naziv */
        while (a != NULL && strcmp(a->naziv, naziv) <= 0) {
            if (strcmp(a->naziv, naziv) == 0) {
                *ukKolicina += a->kolicina;
                *ukNovac += a->kolicina * a->cijena;
            }
            a = a->next;
        }
        r = r->next;
    }
    return 0;
}

/* ---------- oslobadanje memorije ---------- */

void obrisiSve(RacunPos head)
{
    while (head->next != NULL) {
        RacunPos r = head->next;
        head->next = r->next;

        while (r->artikliHead.next != NULL) {
            ArtiklPos a = r->artikliHead.next;
            r->artikliHead.next = a->next;
            free(a);
        }
        free(r);
    }
}

/* ---------- pomocno: ucitaj red s tipkovnice bez '\n' ---------- */

int ucitajRed(const char* poruka, char* buf, int n)
{
    printf("%s", poruka);
    if (!fgets(buf, n, stdin))
        return -1;
    buf[strcspn(buf, "\r\n")] = '\0';
    return 0;
}

int main(void)
{
    Racun head = { "", { "", 0, 0.0, NULL }, NULL };
    char naziv[MAX_NAZIV], od[MAX_LINE], doDatuma[MAX_LINE];
    int kolicina;
    double novac;

    if (procitajSveRacune(&head, "racuni.txt") != 0)
        return EXIT_FAILURE;

    ispisiSve(&head);

    while (1) {
        printf("\n--- Upit (za izlaz upisi 'kraj') ---\n");
        if (ucitajRed("Naziv artikla: ", naziv, MAX_NAZIV) != 0 || strcmp(naziv, "kraj") == 0)
            break;
        if (ucitajRed("Od datuma (YYYY-MM-DD): ", od, MAX_LINE) != 0)
            break;
        if (ucitajRed("Do datuma (YYYY-MM-DD): ", doDatuma, MAX_LINE) != 0)
            break;

        upit(&head, naziv, od, doDatuma, &kolicina, &novac);

        if (kolicina == 0)
            printf("Artikl '%s' nije kupljen u razdoblju %s - %s.\n", naziv, od, doDatuma);
        else
            printf("Artikl '%s' u razdoblju %s - %s: kupljeno %d kom, potroseno %.2f EUR.\n",
                   naziv, od, doDatuma, kolicina, novac);
    }

    obrisiSve(&head);
    return EXIT_SUCCESS;
}
