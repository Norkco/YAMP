#ifndef SEM_H
#define SEM_H
#include <cstdio>
#include "hash.h"
class sm {
private:
    tok* toks;
    int cnt;
    FILE* out;
    char** vars;
    int vCnt;
    int vCap;
    int cur;
    int lbl;
    char* cpStr(const char* s) {
        int n = 0;
        while (s[n] != '\0') n++;
        char* r = new char[n + 1];
        for (int i = 0; i <= n; i++) r[i] = s[i];
        return r;
    }
    bool eq(const char* a, const char* b) {
        int i = 0;
        while (a[i] != '\0' && b[i] != '\0') {
            if (a[i] != b[i]) return false;
            i++;
        }
        return a[i] == b[i];
    }
    bool decl(const char* name) {
        for (int i = 0; i < vCnt; i++) {
            if (eq(vars[i], name)) return true;
        }
        return false;
    }
    void rep(const char* msg, const tok& t) {
        fprintf(out, "Sem error (Line: %d, Position: %d): %s '%s'\n",
            t.line, t.pos, msg, t.text == nullptr ? "" : t.text);
    }
    void addVar(const tok& t) {
        if (decl(t.text)) {
            rep("variable is already declared:", t);
            return;
        }
        if (vCnt >= vCap) {
            int nCap = vCap * 2;
            char** nVars = new char*[nCap];
            for (int i = 0; i < vCnt; i++) nVars[i] = vars[i];
            delete[] vars;
            vars = nVars;
            vCap = nCap;
        }
        vars[vCnt++] = cpStr(t.text);
    }
    bool isTok(int i, int type, const char* text = nullptr) {
        if (i < 0 || i >= cnt || toks[i].type != type) return false;
        if (text == nullptr) return true;
        return eq(toks[i].text, text);
    }
    int bStart() {
        int i = 0;
        while (i < cnt && toks[i].type == TE) i++;
        if (isTok(i, TK, "int")) i++;
        if (isTok(i, TI)) i++;
        if (isTok(i, TO, "(")) i++;
        if (isTok(i, TO, ")")) i++;
        if (isTok(i, TO, "{")) i++;
        return i;
    }
    void chkDecl() {
        int i = bStart();
        while (i < cnt) {
            if (toks[i].type == TE) { i++; continue; }
            if (isTok(i, TK, "int")) {
                i++;
                while (i < cnt) {
                    if (toks[i].type == TE) { i++; continue; }
                    if (!isTok(i, TI)) break;
                    addVar(toks[i]);
                    i++;
                    if (isTok(i, TO, ",")) { i++; continue; }
                    break;
                }
            } else {
                i++;
            }
        }
    }
    void chkUse() {
        int i = bStart();
        bool dList = false;
        while (i < cnt) {
            if (toks[i].type == TE) { i++; continue; }
            if (isTok(i, TK, "int")) { dList = true; i++; continue; }
            if (dList) {
                if (isTok(i, TI)) { i++; continue; }
                if (isTok(i, TO, ",")) { i++; continue; }
                if (isTok(i, TO, ";")) { dList = false; i++; continue; }
                dList = false;
            }
            if (isTok(i, TI) && !decl(toks[i].text)) {
                rep("use of undeclared variable:", toks[i]);
            }
            i++;
        }
    }
    int skipErr(int idx) {
        while (idx < cnt && toks[idx].type == TE) idx++;
        return idx;
    }
    bool at(int type, const char* text = nullptr) {
        cur = skipErr(cur);
        if (cur >= cnt || toks[cur].type != type) return false;
        if (text == nullptr) return true;
        return eq(toks[cur].text, text);
    }
    bool take(int type, const char* text = nullptr) {
        if (!at(type, text)) return false;
        cur++;
        return true;
    }
    void pfSimple() {
        if (at(TI) || at(TC)) {
            fprintf(out, "%s ", toks[cur].text);
            cur++;
        } else if (take(TO, "(")) {
            pfExpr();
            take(TO, ")");
        } else {
            if (cur < cnt) cur++;
        }
    }
    void pfExpr() {
        pfSimple();
        if (at(TO, "+") || at(TO, "-")) {
            char op[2];
            op[0] = toks[cur].text[0];
            op[1] = '\0';
            cur++;
            pfExpr();
            fprintf(out, "%s ", op);
        }
    }
    void pfCond() {
        pfExpr();
        if (at(TO, "==") || at(TO, "!=") ||
            at(TO, "<") || at(TO, ">") ||
            at(TO, "<=") || at(TO, ">=")) {
            char op[3];
            int j = 0;
            while (toks[cur].text[j] != '\0' && j < 2) {
                op[j] = toks[cur].text[j];
                j++;
            }
            op[j] = '\0';
            cur++;
            pfExpr();
            fprintf(out, "%s ", op);
        }
    }
    void pfOps(bool stopBr) {
        while (at(TI) || at(TK, "do")) {
            if (stopBr && at(TO, "}")) break;
            int bf = cur;
            if (at(TI)) {
                char* id = cpStr(toks[cur].text);
                cur++;
                take(TO, "=");
                pfExpr();
                take(TO, ";");
                fprintf(out, "%s = ", id);
                delete[] id;
            } else if (take(TK, "do")) {
                int lb = lbl++;
                take(TO, "{");
                fprintf(out, "L%d: ", lb);
                pfOps(true);
                take(TO, "}");
                take(TK, "while");
                take(TO, "(");
                pfCond();
                take(TO, ")");
                take(TO, ";");
                fprintf(out, "L%d JNZ ", lb);
            }
            if (cur == bf) cur++;
            cur = skipErr(cur);
        }
    }
    void mkPf() {
        fprintf(out, "\nPOST NOT\n");
        cur = 0;
        take(TK, "int");
        if (at(TI)) cur++;
        take(TO, "(");
        take(TO, ")");
        take(TO, "{");
        while (at(TK, "int")) {
            take(TK, "int");
            while (at(TI)) {
                fprintf(out, "%s int DECL ", toks[cur].text);
                cur++;
                if (!take(TO, ",")) break;
            }
            take(TO, ";");
        }
        pfOps(false);
        if (take(TK, "return")) {
            if (at(TI)) {
                fprintf(out, "%s ", toks[cur].text);
                cur++;
            }
            take(TO, ";");
            fprintf(out, "RETURN ");
        }
        fprintf(out, "\n");
    }
public:
    sm(tok* input, int n, FILE* o) {
        toks = input;
        cnt = n;
        out = o;
        vCap = 16;
        vCnt = 0;
        vars = new char*[vCap];
        cur = 0;
        lbl = 0;
    }
    virtual ~sm() {
        for (int i = 0; i < vCnt; i++) delete[] vars[i];
        delete[] vars;
    }
    void run() {
        fprintf(out, "\nSEM ANALYSIS\n");
        chkDecl();
        chkUse();
        mkPf();
    }
};
#endif