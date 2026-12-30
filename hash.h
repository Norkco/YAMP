#ifndef HASH_H
#define HASH_H
#include <cstdio>
enum tt {
    TK,
    TI,
    TC,
    TO,
    TE,
    TF
};
struct tok {
    int type;
    char* text;
    int line;
    int pos;
    const char* errmsg;
};
struct nd {
    char* text;
    int type;
    int index;
    nd* next;
};
class ht {
private:
    nd** tbl;
    int cap;
    int sz;
    int hsh(const char* s, int c) {
        unsigned int h = 0;
        for (int i = 0; s[i] != '\0'; i++) {
            h = (h * 31 + (unsigned char)s[i]) % (unsigned int)c;
        }
        return (int)h;
    }
    bool eq(const char* a, const char* b) {
        int i = 0;
        while (a[i] != '\0' && b[i] != '\0') {
            if (a[i] != b[i]) return false;
            i++;
        }
        return a[i] == b[i];
    }
    char* cpStr(const char* s) {
        int n = 0;
        while (s[n] != '\0') n++;
        char* r = new char[n + 1];
        for (int i = 0; i <= n; i++) r[i] = s[i];
        return r;
    }
    void rsz() {
        int nCap = cap * 2;
        nd** nTbl = new nd*[nCap];
        for (int i = 0; i < nCap; i++) nTbl[i] = nullptr;
        for (int i = 0; i < cap; i++) {
            nd* c = tbl[i];
            while (c != nullptr) {
                nd* nx = c->next;
                c->index = hsh(c->text, nCap);
                c->next = nTbl[c->index];
                nTbl[c->index] = c;
                c = nx;
            }
        }
        delete[] tbl;
        tbl = nTbl;
        cap = nCap;
    }
public:
    ht(int c = 500) {
        if (c <= 0) c = 1;
        cap = c;
        sz = 0;
        tbl = new nd*[cap];
        for (int i = 0; i < cap; i++) tbl[i] = nullptr;
    }
    ~ht() {
        for (int i = 0; i < cap; i++) {
            nd* c = tbl[i];
            while (c != nullptr) {
                nd* td = c;
                c = c->next;
                delete[] td->text;
                delete td;
            }
        }
        delete[] tbl;
    }
    int put(const char* text, int type) {
        if (text == nullptr) return -1;
        if (sz > cap * 3 / 4) rsz();
        int h = hsh(text, cap);
        nd* c = tbl[h];
        while (c != nullptr) {
            if (eq(c->text, text)) return c->index;
            c = c->next;
        }
        nd* nn = new nd;
        nn->text = cpStr(text);
        nn->type = type;
        nn->index = h;
        nn->next = tbl[h];
        tbl[h] = nn;
        sz++;
        return nn->index;
    }
    void dump(FILE* f) {
        if (f == nullptr) return;
        fprintf(f, "Type | Lex| Index in table\n");
        for (int i = 0; i < cap; i++) {
            nd* c = tbl[i];
            while (c != nullptr) {
                const char* tn = "UNKNOWN";
                if (c->type == TK) tn = "KEYWORD";
                else if (c->type == TI) tn = "IDENTIFIER";
                else if (c->type == TC) tn = "CONSTANT";
                else if (c->type == TO) tn = "OPERATOR";
                fprintf(f, "%s | %s | %d\n", tn, c->text, c->index);
                c = c->next;
            }
        }
    }
};
#endif