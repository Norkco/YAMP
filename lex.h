#ifndef LEX_H
#define LEX_H
#include <cstdio>
#include "hash.h"
enum st {
    ST,
    WD,
    NM,
    OP,
    ER,
    AC
};
class lx {
private:
    FILE* f;
    int ln;
    int ps;
    ht* h;
    char cc;
    bool eof;
    const char* kw[4] = { "int", "return", "do", "while" };
    bool isL(char c) {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
    }
    bool isD(char c) {
        return c >= '0' && c <= '9';
    }
    bool isS(char c) {
        return c == ' ' || c == '\t' || c == '\r' || c == '\n';
    }
    bool eq(const char* a, const char* b) {
        int i = 0;
        while (a[i] != '\0' && b[i] != '\0') {
            if (a[i] != b[i]) return false;
            i++;
        }
        return a[i] == b[i];
    }
    int kwType(const char* w) {
        for (int i = 0; i < 4; i++) {
            if (eq(w, kw[i])) return TK;
        }
        return TI;
    }
    void rd() {
        int c = fgetc(f);
        if (c == EOF) {
            cc = '\0';
            eof = true;
        } else {
            cc = (char)c;
            if (cc == '\n') { ln++; ps = 0; }
            else ps++;
        }
    }
    void unrd() {
    }
    void psh(char* buf, int& n, bool& ovf) {
        if (n < 999) buf[n++] = cc;
        else ovf = true;
    }
    char* mkStr(const char* buf, int n) {
        char* r = new char[n + 1];
        for (int i = 0; i < n; i++) r[i] = buf[i];
        r[n] = '\0';
        return r;
    }
public:
    lx(FILE* in, ht* htbl) {
        f = in;
        ln = 1;
        ps = 0;
        h = htbl;
        cc = '\0';
        eof = false;
        rd();
    }
    tok next() {
        tok res;
        res.type = TF;
        res.text = nullptr;
        res.line = ln;
        res.pos = ps;
        res.errmsg = nullptr;
        while (!eof && isS(cc)) rd();
        if (eof) {
            res.type = TF;
            res.line = ln;
            res.pos = ps;
            return res;
        }
        res.line = ln;
        res.pos = ps;
        char buf[1000];
        int bLen = 0;
        bool ovf = false;
        st cur = ST;
        while (cur != AC && cur != ER) {
            switch (cur) {
            case ST:
                if (isL(cc)) {
                    psh(buf, bLen, ovf); rd(); cur = WD;
                } else if (isD(cc)) {
                    psh(buf, bLen, ovf); rd(); cur = NM;
                } else if (cc == '=' || cc == '!' || cc == '<' || cc == '>') {
                    psh(buf, bLen, ovf); rd(); cur = OP;
                } else if (cc == '+' || cc == '-' ||
                           cc == '{' || cc == '}' ||
                           cc == '(' || cc == ')' ||
                           cc == ';' || cc == ',') {
                    psh(buf, bLen, ovf); rd(); cur = AC;
                } else {
                    psh(buf, bLen, ovf); rd(); cur = ER;
                }
                break;
            case WD:
                if (isL(cc) || isD(cc)) {
                    psh(buf, bLen, ovf); rd();
                } else {
                    unrd(); cur = AC;
                }
                break;
            case NM:
                if (isL(cc) || isD(cc)) {
                    psh(buf, bLen, ovf); rd();
                } else {
                    unrd(); cur = AC;
                }
                break;
            case OP:
                if (cc == '=') {
                    psh(buf, bLen, ovf); rd(); cur = AC;
                } else {
                    unrd(); cur = AC;
                }
                break;
            default:
                cur = ER;
            }
        }
        buf[bLen] = '\0';
        res.text = mkStr(buf, bLen);
        if (ovf) {
            res.type = TE;
            res.errmsg = "lexeme too long (max 999 characters)";
            return res;
        }
        if (cur == ER) {
            res.type = TE;
            res.errmsg = "invalid character";
            return res;
        }
        if (bLen == 1 && buf[0] == '!') {
            res.type = TE;
            res.errmsg = "expected '!=' after '!'";
            return res;
        }
        if (bLen > 0 && (isL(buf[0]) || isD(buf[0]))) {
            bool hL = false;
            bool hD = false;
            for (int i = 0; buf[i] != '\0'; i++) {
                if (isL(buf[i])) hL = true;
                if (isD(buf[i])) hD = true;
            }
            if (isL(buf[0])) {
                if (hD) {
                    res.type = TE;
                    res.errmsg = "identifier contains digits";
                    return res;
                }
                res.type = kwType(res.text);
                h->put(res.text, res.type);
                return res;
            } else {
                if (hL) {
                    res.type = TE;
                    res.errmsg = "integer constant contains letters";
                    return res;
                }
                res.type = TC;
                h->put(res.text, res.type);
                return res;
            }
        }
        res.type = TO;
        h->put(res.text, res.type);
        return res;
    }
};
#endif