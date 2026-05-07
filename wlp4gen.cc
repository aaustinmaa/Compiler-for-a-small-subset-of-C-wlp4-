#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <memory>
#include <functional>

static const std::set<std::string> NONTERMINALS = {
    "start", "procedures", "procedure", "main",
    "params", "paramlist",
    "type", "dcls", "dcl",
    "statements", "statement",
    "test", "expr", "term", "factor", "lvalue",
    "arglist"
};

struct Node {
    std::string              rule;
    std::string              lhs;
    std::vector<std::string> rhs;
    std::vector<std::shared_ptr<Node>> children;
    std::string              type;
    bool                     terminal;

    explicit Node(std::string r, std::string ty = "")
        : rule(std::move(r)), type(std::move(ty)), terminal(false)
    {
        std::istringstream iss(rule);
        iss >> lhs;
        std::string tok;
        while (iss >> tok) rhs.push_back(tok);
        terminal = (NONTERMINALS.count(lhs) == 0);
    }
};

using NPtr = std::shared_ptr<Node>;

static NPtr readNode(const std::vector<std::string>& lines, int& pos)
{
    std::string line = lines[pos++];
    std::string rule = line, type;
    auto sep = line.rfind(" : ");
    if (sep != std::string::npos) {
        rule = line.substr(0, sep);
        type = line.substr(sep + 3);
    }
    auto nd = std::make_shared<Node>(std::move(rule), std::move(type));
    if (!nd->terminal)
        for (auto& sym : nd->rhs) {
            if (sym == ".EMPTY") break;
            nd->children.push_back(readNode(lines, pos));
        }
    return nd;
}

struct VarInfo { std::string type; int fpOffset; };

static std::map<std::string, VarInfo> symTable;
static std::map<std::string, int> procParams;
static int labelCnt = 0;

static std::string newLabel(const std::string& prefix)
{ return prefix + std::to_string(labelCnt++); }

static void emit(const std::string& s) { std::cout << s << '\n'; }

static void emitLoadConst(const std::string& reg, long long val)
{
    emit("    ldr " + reg + ", 8");
    emit("    b 12");
    emit("    .8byte " + std::to_string(val));
}

static void emitStur(const std::string& reg, const std::string& base, int offset)
{
    if (offset >= -256 && offset <= 255) {
        emit("    stur " + reg + ", [" + base + ", " + std::to_string(offset) + "]");
    } else {
        emitLoadConst("x10", offset);
        emit("    add x10, " + base + ", x10");
        emit("    stur " + reg + ", [x10, 0]");
    }
}

static void emitLdur(const std::string& reg, const std::string& base, int offset)
{
    if (offset >= -256 && offset <= 255) {
        emit("    ldur " + reg + ", [" + base + ", " + std::to_string(offset) + "]");
    } else {
        emitLoadConst("x10", offset);
        emit("    add x10, " + base + ", x10");
        emit("    ldur " + reg + ", [x10, 0]");
    }
}

static void push(const std::string& reg)
{
    emit("    stur " + reg + ", [sp, -8]");
    emitLoadConst("x9", 8);
    emit("    sub sp, sp, x9");
}

static void pop(const std::string& reg)
{
    emit("    ldur " + reg + ", [sp, 0]");
    emitLoadConst("x9", 8);
    emit("    add sp, sp, x9");
}

static std::string typeOf(const NPtr& typeNode)
{ return (typeNode->rhs.size() > 1 && typeNode->rhs[1] == "STAR") ? "long*" : "long"; }

static int countLocals(const NPtr& dcls)
{
    if (dcls->rhs.empty() || dcls->rhs[0] == ".EMPTY") return 0;
    return 1 + countLocals(dcls->children[0]);
}

static int countParamList(const NPtr& pl)
{
    if (pl->rhs.size() == 1) return 1;
    return 1 + countParamList(pl->children[2]);
}

static int countParams(const NPtr& params)
{
    if (params->rhs.empty() || params->rhs[0] == ".EMPTY") return 0;
    return countParamList(params->children[0]);
}

static void collectParamList(const NPtr& pl,
    std::vector<std::pair<std::string, std::string>>& out)
{
    const NPtr& dcl = pl->children[0];
    out.push_back({dcl->children[1]->rhs[0], typeOf(dcl->children[0])});
    if (pl->rhs.size() > 1) collectParamList(pl->children[2], out);
}

static std::vector<std::pair<std::string, std::string>> getParams(const NPtr& params)
{
    std::vector<std::pair<std::string, std::string>> result;
    if (!params->rhs.empty() && params->rhs[0] != ".EMPTY")
        collectParamList(params->children[0], result);
    return result;
}

static void collectProcedures(const NPtr& procs)
{
    if (procs->rhs[0] == "main") {
        procParams["wain"] = 2;
    } else {
        const NPtr& proc = procs->children[0];
        std::string name = proc->children[1]->rhs[0];
        procParams[name] = countParams(proc->children[3]);
        collectProcedures(procs->children[1]);
    }
}

static void loadVar(const std::string& reg, const std::string& name)
{
    int off = symTable.at(name).fpOffset;
    emitLdur(reg, "x29", off);
}

static const std::map<std::string, std::string> BCC = {
    {"EQ","b.eq"}, {"NE","b.ne"},
    {"LT","b.lt"}, {"LE","b.le"},
    {"GE","b.ge"}, {"GT","b.gt"}
};

static const std::map<std::string, std::string> UBCC = {
    {"EQ","b.eq"}, {"NE","b.ne"},
    {"LT","b.lo"}, {"LE","b.ls"},
    {"GE","b.hs"}, {"GT","b.hi"}
};

static void genExpr      (const NPtr& e);
static void genStatements(const NPtr& stmts);
static void genArglist   (const NPtr& al);
static void genLvalueAddr(const NPtr& lv);

static void genFactor(const NPtr& f)
{
    const auto& head = f->rhs[0];

    if (head == "NUM") {
        emitLoadConst("x0", std::stoll(f->children[0]->rhs[0]));

    } else if (head == "NULL") {
        emitLoadConst("x0", -65536);

    } else if (head == "ID" && f->rhs.size() == 1) {
        loadVar("x0", f->children[0]->rhs[0]);

    } else if (head == "LPAREN") {
        genExpr(f->children[1]);

    } else if (head == "GETCHAR") {
        emit("    ldr x9, 8");
        emit("    b 12");
        emit("    .8byte 0xc000000000010000");
        emit("    ldur x0, [x9, 0]");

    } else if (head == "AMP") {
        genLvalueAddr(f->children[1]);

    } else if (head == "STAR") {
        genFactor(f->children[1]);
        emit("    ldur x0, [x0, 0]");

    } else if (head == "NEW") {
        genExpr(f->children[3]);
        emit("    ldr x9, 8");
        emit("    b 12");
        emit("    .8byte new");
        emit("    blr x9");
        auto okLbl = newLabel("newok");
        emit("    cmp x0, xzr");
        emit("    b.ne " + okLbl);
        emitLoadConst("x0", -65536);
        emit(okLbl + ":");

    } else if (f->rhs.size() >= 3 && f->rhs[1] == "LPAREN") {
        std::string procName = f->children[0]->rhs[0];
        if (f->rhs.size() > 3) genArglist(f->children[2]);
        emit("    ldr x9, 8");
        emit("    b 12");
        emit("    .8byte " + procName);
        emit("    blr x9");
        int numArgs = procParams.at(procName);
        if (numArgs > 0) {
            emitLoadConst("x9", 8 * numArgs);
            emit("    add sp, sp, x9");
        }
    }
}

static void genTerm(const NPtr& t)
{
    if (t->rhs.size() == 1) { genFactor(t->children[0]); return; }

    genTerm(t->children[0]);
    push("x0");
    genFactor(t->children[2]);
    pop("x1");

    const auto& op = t->rhs[1];
    if (op == "STAR") {
        emit("    mul x0, x1, x0");
    } else if (op == "SLASH") {
        emit("    sdiv x0, x1, x0");
    } else {
        // no msub in this ISA, compute remainder manually
        emit("    sdiv x9, x1, x0");
        emit("    mul  x9, x9, x0");
        emit("    sub  x0, x1, x9");
    }
}

static void genExpr(const NPtr& e)
{
    if (e->lhs == "factor") { genFactor(e); return; }
    if (e->lhs == "term")   { genTerm(e);   return; }

    if (e->rhs.size() == 1) { genTerm(e->children[0]); return; }

    genExpr(e->children[0]);
    push("x0");
    genTerm(e->children[2]);
    pop("x1");

    const auto& op = e->rhs[1];
    const auto& lhsType = e->children[0]->type;
    const auto& rhsType = e->children[2]->type;

    if (op == "PLUS") {
        if (lhsType == "long*") {
            emitLoadConst("x9", 8);
            emit("    mul x0, x0, x9");
            emit("    add x0, x1, x0");
        } else if (rhsType == "long*") {
            emitLoadConst("x9", 8);
            emit("    mul x1, x1, x9");
            emit("    add x0, x1, x0");
        } else {
            emit("    add x0, x1, x0");
        }
    } else {
        if (lhsType == "long*" && rhsType == "long*") {
            emit("    sub x0, x1, x0");
            emitLoadConst("x9", 8);
            emit("    sdiv x0, x0, x9");
        } else if (lhsType == "long*") {
            emitLoadConst("x9", 8);
            emit("    mul x0, x0, x9");
            emit("    sub x0, x1, x0");
        } else {
            emit("    sub x0, x1, x0");
        }
    }
}

static void genArglist(const NPtr& al)
{
    genExpr(al->children[0]);
    push("x0");
    if (al->rhs.size() > 1) genArglist(al->children[2]);
}

static void genTest(const NPtr& test,
                    const std::string& trueLabel,
                    const std::string& falseLabel)
{
    genExpr(test->children[0]);
    push("x0");
    genExpr(test->children[2]);
    pop("x1");
    emit("    cmp x1, x0");
    bool isPtr = (test->children[0]->type == "long*");
    const auto& condMap = isPtr ? UBCC : BCC;
    emit("    " + condMap.at(test->rhs[1]) + " " + trueLabel);
    emit("    b " + falseLabel);
}

static void genLvalueAddr(const NPtr& lv)
{
    if (lv->rhs[0] == "ID") {
        int off = symTable.at(lv->children[0]->rhs[0]).fpOffset;
        emitLoadConst("x0", (long long)(-off));
        emit("    sub x0, x29, x0");
    } else if (lv->rhs[0] == "LPAREN") {
        genLvalueAddr(lv->children[1]);
    } else if (lv->rhs[0] == "STAR") {
        genFactor(lv->children[1]);
    }
}

static void genStatement(const NPtr& s)
{
    const auto& head = s->rhs[0];

    if (head == "lvalue") {
        genExpr(s->children[2]);
        push("x0");
        genLvalueAddr(s->children[0]);
        pop("x1");
        emit("    stur x1, [x0, 0]");

    } else if (head == "IF") {
        auto tLbl = newLabel("iftrue");
        auto fLbl = newLabel("iffalse");
        auto eLbl = newLabel("ifend");
        genTest(s->children[2], tLbl, fLbl);
        emit(tLbl + ":");
        genStatements(s->children[5]);
        emit("    b " + eLbl);
        emit(fLbl + ":");
        genStatements(s->children[9]);
        emit(eLbl + ":");

    } else if (head == "WHILE") {
        auto condLbl = newLabel("whilecond");
        auto bodyLbl = newLabel("whilebody");
        auto endLbl  = newLabel("whileend");
        emit(condLbl + ":");
        genTest(s->children[2], bodyLbl, endLbl);
        emit(bodyLbl + ":");
        genStatements(s->children[5]);
        emit("    b " + condLbl);
        emit(endLbl + ":");

    } else if (head == "PRINTLN") {
        genExpr(s->children[2]);
        emit("    ldr x9, 8");
        emit("    b 12");
        emit("    .8byte print");
        emit("    blr x9");

    } else if (head == "PUTCHAR") {
        genExpr(s->children[2]);
        emit("    ldr x9, 8");
        emit("    b 12");
        emit("    .8byte 0xc000000000010008");
        emit("    stur x0, [x9, 0]");

    } else if (head == "DELETE") {
        genExpr(s->children[3]);
        auto skipLbl = newLabel("delskip");
        emitLoadConst("x9", -65536);
        emit("    cmp x0, x9");
        emit("    b.eq " + skipLbl);
        emit("    ldr x9, 8");
        emit("    b 12");
        emit("    .8byte delete");
        emit("    blr x9");
        emit(skipLbl + ":");
    }
}

static void genStatements(const NPtr& stmts)
{
    if (stmts->rhs.empty() || stmts->rhs[0] == ".EMPTY") return;
    genStatements(stmts->children[0]);
    genStatement (stmts->children[1]);
}

static void genDcls(const NPtr& dcls, int& nextOffset)
{
    if (dcls->rhs.empty() || dcls->rhs[0] == ".EMPTY") return;

    genDcls(dcls->children[0], nextOffset);

    const NPtr& dcl  = dcls->children[1];
    const NPtr& init = dcls->children[3];

    std::string name = dcl->children[1]->rhs[0];
    std::string ty   = typeOf(dcl->children[0]);

    symTable[name] = {ty, nextOffset};

    if (init->lhs == "NUM") {
        emitLoadConst("x9", std::stoll(init->rhs[0]));
    } else {
        emitLoadConst("x9", -65536);
    }
    emitStur("x9", "x29", nextOffset);
    nextOffset -= 8;
}

static void genPrologue(const std::string& label, int frameSize)
{
    emit(label + ":");
    emitLoadConst("x9", frameSize);
    emit("    sub sp, sp, x9");
    emitStur("x29", "sp", frameSize - 16);
    emitStur("x30", "sp", frameSize - 8);
    emitLoadConst("x29", frameSize - 16);
    emit("    add x29, sp, x29");
}

static void genEpilogue(int frameSize)
{
    emitLdur("x29", "sp", frameSize - 16);
    emitLdur("x30", "sp", frameSize - 8);
    emitLoadConst("x9", frameSize);
    emit("    add sp, sp, x9");
    emit("    br x30");
}

static void genMain(const NPtr& mainNode)
{
    symTable.clear();

    const NPtr& dcl1 = mainNode->children[3];
    const NPtr& dcl2 = mainNode->children[5];
    std::string name1 = dcl1->children[1]->rhs[0];
    std::string name2 = dcl2->children[1]->rhs[0];
    std::string type1 = typeOf(dcl1->children[0]);
    std::string type2 = typeOf(dcl2->children[0]);

    int numLocals = countLocals(mainNode->children[8]);
    int numVars   = 2 + numLocals;
    int frameSize = 16 + 8 * numVars;
    if (numVars % 2 != 0) frameSize += 8;

    genPrologue("wain", frameSize);

    symTable[name1] = {type1, -8};
    emitStur("x0", "x29", -8);
    symTable[name2] = {type2, -16};
    emitStur("x1", "x29", -16);

    if (type1 != "long*") emitLoadConst("x1", 0);
    emit("    ldr x9, 8");
    emit("    b 12");
    emit("    .8byte init");
    emit("    blr x9");

    int nextOffset = -24;
    genDcls(mainNode->children[8], nextOffset);

    genStatements(mainNode->children[9]);

    genExpr(mainNode->children[11]);

    genEpilogue(frameSize);
}

static void genProcedure(const NPtr& proc)
{
    symTable.clear();

    std::string name = proc->children[1]->rhs[0];
    auto params = getParams(proc->children[3]);
    int numParams = (int)params.size();
    int numLocals = countLocals(proc->children[6]);
    int numVars = numParams + numLocals;
    int frameSize = 16 + 8 * numVars;
    if (numVars % 2 != 0) frameSize += 8;

    genPrologue(name, frameSize);

    for (int i = 0; i < numParams; i++) {
        int srcOffset = 16 + 8 * (numParams - 1 - i);
        int dstOffset = -(8 * (i + 1));
        symTable[params[i].first] = {params[i].second, dstOffset};
        emitLdur("x9", "x29", srcOffset);
        emitStur("x9", "x29", dstOffset);
    }

    int nextOffset = -(8 * (numParams + 1));
    genDcls(proc->children[6], nextOffset);
    genStatements(proc->children[7]);
    genExpr(proc->children[9]);
    genEpilogue(frameSize);
}

int main()
{
    std::vector<std::string> lines;
    std::string line;
    while (std::getline(std::cin, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!line.empty()) lines.push_back(line);
    }

    int pos = 0;
    NPtr root = readNode(lines, pos);

    emit(".import print");
    emit(".import init");
    emit(".import new");
    emit(".import delete");
    emit("b wain");

    NPtr procs = (root->lhs == "start") ? root->children[1] : root;
    collectProcedures(procs);

    std::function<void(const NPtr&)> emitAll = [&](const NPtr& p) {
        if (p->rhs[0] == "main") {
            genMain(p->children[0]);
        } else {
            genProcedure(p->children[0]);
            emitAll(p->children[1]);
        }
    };
    emitAll(procs);

    return 0;
}
