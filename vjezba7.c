#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_IME 64

typedef struct Dir* PozicijaDir;
typedef struct Dir {
    char ime[MAX_IME];
    PozicijaDir child;
    PozicijaDir sibling;
} Dir;

typedef struct Stog* PozicijaStog;
typedef struct Stog {
    PozicijaDir dir;
    PozicijaStog next;
} Stog;

PozicijaDir NoviDir(const char* ime);
int MakeDir(PozicijaDir trenutni, const char* ime);
PozicijaDir PronadiDir(PozicijaDir trenutni, const char* ime);
void IspisDir(PozicijaDir trenutni);
void BrisiStablo(PozicijaDir d);

int Push(PozicijaStog s, PozicijaDir d);
PozicijaDir Pop(PozicijaStog s);
void IspisPutanje(PozicijaStog s, PozicijaDir trenutni);
void BrisiStog(PozicijaStog s);

void UcitajIme(char* ime);

int main(void)
{
    PozicijaDir root = NoviDir("C:");
    PozicijaDir trenutni = root;
    Stog stog = { NULL, NULL };
    char ime[MAX_IME];
    int izbor = 0;

    if (!root) return EXIT_FAILURE;

    do {
        printf("\n");
        IspisPutanje(&stog, trenutni);
        printf(">\n");
        printf("1 - md\n2 - cd dir\n3 - cd..\n4 - dir\n5 - izlaz\nIzbor: ");

        if (scanf("%d", &izbor) != 1) {
            int c;
            while ((c = getchar()) != '\n' && c != EOF) ;
            if (c == EOF) break;
            printf("Neispravan unos.\n");
            continue;
        }

        switch (izbor) {
        case 1:
            printf("Ime novog direktorija: ");
            UcitajIme(ime);
            switch (MakeDir(trenutni, ime)) {
            case 0:  printf("Direktorij '%s' stvoren.\n", ime); break;
            case 1:  printf("Direktorij '%s' vec postoji.\n", ime); break;
            default: printf("Greska pri alokaciji memorije.\n");
            }
            break;

        case 2:
            printf("Ime direktorija: ");
            UcitajIme(ime);
            {
                PozicijaDir cilj = PronadiDir(trenutni, ime);
                if (!cilj)
                    printf("Sustav ne moze pronaci direktorij '%s'.\n", ime);
                else if (Push(&stog, trenutni) == 0)
                    trenutni = cilj;
            }
            break;

        case 3:
            {
                PozicijaDir prethodni = Pop(&stog);
                if (prethodni) trenutni = prethodni;
                else printf("Vec ste u korijenskom direktoriju.\n");
            }
            break;

        case 4:
            printf(" Sadrzaj direktorija ");
            IspisPutanje(&stog, trenutni);
            printf("\n");
            IspisDir(trenutni);
            break;

        case 5:
            printf("Izlaz.\n");
            break;

        default:
            printf("Nepostojeca opcija.\n");
        }
    } while (izbor != 5);

    BrisiStog(&stog);
    BrisiStablo(root);
    return EXIT_SUCCESS;
}

PozicijaDir NoviDir(const char* ime)
{
    PozicijaDir d = (PozicijaDir)malloc(sizeof(Dir));
    if (!d) return NULL;
    strncpy(d->ime, ime, MAX_IME - 1);
    d->ime[MAX_IME - 1] = '\0';
    d->child = NULL;
    d->sibling = NULL;
    return d;
}

int MakeDir(PozicijaDir trenutni, const char* ime)
{
    PozicijaDir novi, prev = NULL, p = trenutni->child;

    while (p && strcmp(p->ime, ime) < 0) {
        prev = p;
        p = p->sibling;
    }
    if (p && strcmp(p->ime, ime) == 0)
        return 1;

    novi = NoviDir(ime);
    if (!novi) return -1;

    novi->sibling = p;
    if (prev) prev->sibling = novi;
    else trenutni->child = novi;
    return 0;
}

PozicijaDir PronadiDir(PozicijaDir trenutni, const char* ime)
{
    PozicijaDir p = trenutni->child;
    while (p && strcmp(p->ime, ime) != 0)
        p = p->sibling;
    return p;
}

void IspisDir(PozicijaDir trenutni)
{
    PozicijaDir p = trenutni->child;
    int broj = 0;

    while (p) {
        printf("   <DIR>   %s\n", p->ime);
        broj++;
        p = p->sibling;
    }
    printf("   %d direktorij(a)\n", broj);
}

void BrisiStablo(PozicijaDir d)
{
    if (!d) return;
    BrisiStablo(d->child);
    BrisiStablo(d->sibling);
    free(d);
}

int Push(PozicijaStog s, PozicijaDir d)
{
    PozicijaStog novi = (PozicijaStog)malloc(sizeof(Stog));
    if (!novi) {
        printf("Greska pri alokaciji memorije.\n");
        return -1;
    }
    novi->dir = d;
    novi->next = s->next;
    s->next = novi;
    return 0;
}

PozicijaDir Pop(PozicijaStog s)
{
    PozicijaStog vrh = s->next;
    PozicijaDir d;

    if (!vrh) return NULL;
    d = vrh->dir;
    s->next = vrh->next;
    free(vrh);
    return d;
}

static void IspisStogaRek(PozicijaStog p)
{
    if (!p) return;
    IspisStogaRek(p->next);
    printf("%s\\", p->dir->ime);
}

void IspisPutanje(PozicijaStog s, PozicijaDir trenutni)
{
    IspisStogaRek(s->next);
    printf("%s", trenutni->ime);
}

void BrisiStog(PozicijaStog s)
{
    while (Pop(s)) ;
}

void UcitajIme(char* ime)
{
    if (scanf(" %63s", ime) != 1)
        ime[0] = '\0';
}
