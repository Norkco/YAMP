#ifndef SYNT_H
#define SYNT_H
#include <cstdio>
#include "hash.h"
struct tn {
    char* name;
    bool terminal;
    int line;
    int pos;
    tn* child;
    tn* next;
};
class sy {
private:
    tok* toks;
    int cnt;
    int cur;
    FILE* out;
    tn* rt;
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
    tn* mkNd(const char* name) {
        tn* nd = new tn;
        nd->name = cpStr(name);
        nd->terminal = false;
        nd->line = 0;
        nd->pos = 0;
        nd->child = nullptr;
        nd->next = nullptr;
        return nd;
    }
    tn* mkTerm(const tok& t) {
        tn* nd = mkNd(t.text == nullptr ? "EOF" : t.text);
        nd->terminal = true;
        nd->line = t.line;
        nd->pos = t.pos;
        return nd;
    }
    void addCh(tn* par, tn* ch) {
        if (par == nullptr || ch == nullptr) return;
        if (par->child == nullptr) { par->child = ch; return; }
        tn* c = par->child;
        while (c->next != nullptr) c = c->next;
        c->next = ch;
    }

    void skipErr() {
        while (cur < cnt && toks[cur].type == TE) cur++;
    }
    tok* pk() {
        skipErr();
        if (cur >= cnt || toks[cur].type == TF) return nullptr;
        return &toks[cur];
    }
    bool is(int type, const char* text = nullptr) {
        tok* t = pk();
        if (t == nullptr || t->type != type) return false;
        if (text == nullptr) return true;
        return eq(t->text, text);
    }
    bool acc(int type, const char* text, tn* par) {
        if (!is(type, text)) return false;
        addCh(par, mkTerm(toks[cur]));
        cur++;
        return true;
    }
    bool exp(int type, const char* text, tn* par, const char* desc) {
        if (acc(type, text, par)) return true;
        rep(desc);
        return false;
    }
    void rep(const char* expct) {
        tok* t = pk();
        if (t == nullptr) {
            fprintf(out, "Syntax error: expected %s, found end of file\n", expct);
        } else {
            fprintf(out,
                "Syntax error (Line: %d, Position: %d): expected %s, found '%s'\n",
                t->line, t->pos, expct, t->text);
        }
    }
    void rec() {
        int old = cur;
        while (pk() != nullptr) {
            if (is(TO, ";")) { cur++; break; }
            if (is(TO, "}")) break;
            cur++;
        }
        if (cur == old && pk() != nullptr) cur++;
    }
    tn* pType() {
        tn* nd = mkNd("Type");
        exp(TK, "int", nd, "'int'");
        return nd;
    }
    tn* pFnName() {
        tn* nd = mkNd("FunctionName");
        exp(TI, nullptr, nd, "function name");
        return nd;
    }
    tn* pRelOp() {
        tn* nd = mkNd("RelationOperators");
        if (is(TO, "==") || is(TO, "!=") || is(TO, "<") ||
            is(TO, ">") || is(TO, "<=") || is(TO, ">=")) {
            acc(TO, nullptr, nd);
        } else {
            rep("relational operator (==, !=, <, >, <=, >=)");
        }
        return nd;
    }
    tn* pVarList() {
        tn* nd = mkNd("VarList");
        if (!exp(TI, nullptr, nd, "identifier in variable list")) {
            rec();
            return nd;
        }
        while (is(TO, ",")) {
            acc(TO, ",", nd);
            if (!exp(TI, nullptr, nd, "identifier after comma")) {
                rec();
                break;
            }
        }
        return nd;
    }
    tn* pDescr() {
        tn* nd = mkNd("Descr");
        addCh(nd, pType());
        addCh(nd, pVarList());
        exp(TO, ";", nd, "';' after declaration");
        return nd;
    }
    tn* pSimple() {
        tn* nd = mkNd("SimpleExpr");
        if (is(TI)) {
            acc(TI, nullptr, nd);
        } else if (is(TC)) {
            acc(TC, nullptr, nd);
        } else if (is(TO, "(")) {
            acc(TO, "(", nd);
            addCh(nd, pExpr());
            exp(TO, ")", nd, "')'");
        } else {
            rep("identifier, integer constant or '('");
            if (pk() != nullptr &&
                !is(TO, ";") && !is(TO, ")") && !is(TO, "}")) {
                cur++;
            }
        }
        return nd;
    }
    tn* pExpr() {
        tn* nd = mkNd("Expr");
        addCh(nd, pSimple());
        if (is(TO, "+") || is(TO, "-")) {
            if (is(TO, "+")) acc(TO, "+", nd);
            else acc(TO, "-", nd);
            addCh(nd, pExpr());
        }
        return nd;
    }
    tn* pCond() {
        tn* nd = mkNd("Condition");
        addCh(nd, pExpr());
        addCh(nd, pRelOp());
        addCh(nd, pExpr());
        return nd;
    }
    tn* pOp() {
        tn* nd = mkNd("Op");
        if (is(TI)) {
            acc(TI, nullptr, nd);
            exp(TO, "=", nd, "'=' in assignment");
            addCh(nd, pExpr());
            exp(TO, ";", nd, "';' after assignment");
            acc(TO, ";", nd);
        } else if (is(TK, "do")) {
            acc(TK, "do", nd);
            exp(TO, "{", nd, "'{' after do");
            addCh(nd, pOps(true));
            exp(TO, "}", nd, "'}' after loop body");
            exp(TK, "while", nd, "'while' after do block");
            exp(TO, "(", nd, "'(' before condition");
            addCh(nd, pCond());
            exp(TO, ")", nd, "')' after condition");
        } else {
            rep("assignment or do-while operator");
            if (pk() != nullptr) cur++;
        }
        return nd;
    }
    tn* pOps(bool stopBr) {
        tn* nd = mkNd("Operators");
        int prs = 0;
        while (pk() != nullptr &&
               !is(TK, "return") &&
               !(stopBr && is(TO, "}"))) {
            int bf = cur;
            if (is(TI) || is(TK, "do")) {
                addCh(nd, pOp());
                prs++;
            } else {
                rep("assignment or do-while operator");
                rec();
            }
            if (cur == bf && pk() != nullptr) cur++;
        }
        if (prs == 0) rep("at least one operator");
        return nd;
    }
    tn* pFn() {
        tn* nd = mkNd("Function");
        tn* begin = mkNd("Begin");
        addCh(begin, pType());
        addCh(begin, pFnName());
        exp(TO, "(", begin, "'(' after function name");
        exp(TO, ")", begin, "')' after function name");
        exp(TO, "{", begin, "'{' before function body");
        addCh(nd, begin);

        tn* descs = mkNd("Descriptions");
        int dCnt = 0;
        while (is(TK, "int")) {
            int bf = cur;
            addCh(descs, pDescr());
            dCnt++;
            if (cur == bf && pk() != nullptr) cur++;
        }
        if (dCnt == 0) rep("at least one variable declaration");
        addCh(nd, descs);

        addCh(nd, pOps(false));

        tn* end = mkNd("End");
        exp(TK, "return", end, "'return'");
        exp(TI, nullptr, end, "identifier after return");
        exp(TO, ";", end, "';' after return identifier");
        exp(TO, "}", end, "'}' at end of function");
        addCh(nd, end);

        if (pk() != nullptr) {
            rep("end of input after function");
            while (pk() != nullptr) cur++;
        }
        return nd;
    }
public:
    sy(tok* input, int n, FILE* o) {
        toks = input;
        cnt = n;
        cur = 0;
        out = o;
        rt = nullptr;
    }
    tn* run() {
        rt = pFn();
        return rt;
    }
    void prTree(tn* nd, int d = 0) {
        if (nd == nullptr) return;
        for (int i = 0; i < d; i++) fprintf(out, "  ");
        if (nd->terminal) {
            fprintf(out, "%s [Line: %d, Position: %d]\n",
                nd->name, nd->line, nd->pos);
        } else {
            fprintf(out, "<%s>\n", nd->name);
        }
        tn* ch = nd->child;
        while (ch != nullptr) {
            prTree(ch, d + 1);
            ch = ch->next;
        }
    }
    static void delTree(tn* nd) {
        if (nd == nullptr) return;
        tn* ch = nd->child;
        while (ch != nullptr) {
            tn* nCh = ch->next;
            delTree(ch);
            ch = nCh;
        }
        delete[] nd->name;
        delete nd;
    }
};
#endif