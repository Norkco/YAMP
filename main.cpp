#include <cstdio>
#include "lex.h"
#include "synt.h"
#include "sem.h"
using namespace std;
const char* tName(int type) {
    switch (type) {
    case TK: return "KEYWORD";
    case TI: return "IDENTIFIER";
    case TC: return "CONSTANT";
    case TO: return "OPERATOR";
    case TE: return "ERROR";
    case TF: return "EOF";
    default: return "UNKNOWN";
    }
}
void addTok(tok*& toks, int& cnt, int& cap, const tok& nt) {
    if (cnt >= cap) {
        int nCap = cap * 2;
        tok* nToks = new tok[nCap];
        for (int i = 0; i < cnt; i++) nToks[i] = toks[i];
        delete[] toks;
        toks = nToks;
        cap = nCap;
    }
    toks[cnt++] = nt;
}
int main() {
    FILE* in = fopen("C:\\Users\\askza\\CLionProjects\\YAMP\\input.txt", "r");
    if (!in) {
        printf("cant open input.txt\n");
        return 1;
    }
    FILE* out = fopen("C:\\Users\\askza\\CLionProjects\\YAMP\\output.txt", "w");
    if (!out) {
        printf("cant create output.txt\n");
        fclose(in);
        return 1;
    }
    ht htbl(500);
    lx lxer(in, &htbl);
    int cap = 100;
    int cnt = 0;
    tok* toks = new tok[cap];
    fprintf(out, "LEX ANALYSIS\n");
    tok ct;
    do {
        ct = lxer.next();
        addTok(toks, cnt, cap, ct);
        if (ct.type == TE) {
            fprintf(out,
                "Lex error (Line: %d, Position: %d): %s: '%s'\n",
                ct.line, ct.pos,
                ct.errmsg != nullptr ? ct.errmsg : "invalid lexeme",
                ct.text);
        } else if (ct.type != TF) {
            fprintf(out,
                "Token: %-10s | Text: %-12s | Line: %d | Position: %d\n",
                tName(ct.type), ct.text,
                ct.line, ct.pos);
        }
    } while (ct.type != TF);
    fprintf(out, "\nHASH TABLE\n");
    htbl.dump(out);
    fprintf(out, "\nSYNTAX ANALYSIS\n");
    sy syn(toks, cnt, out);
    tn* tr = syn.run();
    fprintf(out, "\nPARSE TREE\n");
    syn.prTree(tr);
    sm sem(toks, cnt, out);
    sem.run();
    sy::delTree(tr);
    for (int i = 0; i < cnt; i++) delete[] toks[i].text;
    delete[] toks;
    fclose(in);
    fclose(out);
    printf("complete, check output.txt\n");
    return 0;
}