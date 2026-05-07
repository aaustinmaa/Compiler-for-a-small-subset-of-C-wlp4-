#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <memory>

const std::set<std::string> NONTERMINALS = {
    "start", "procedures", "procedure", "main",
    "params", "paramlist",
    "type", "dcls", "dcl",
    "statements", "statement",
    "test",
    "expr", "term", "factor", "lvalue",
    "arglist"
};

struct Node {
    std::string              rule;
    std::string              lhs;
    std::vector<std::string> rhs;
    std::vector<std::shared_ptr<Node>> children;
    std::string              type;
    bool                     terminal;

    explicit Node(const std::string& r) : rule(r), terminal(false) {
        std::istringstream iss(r);
        iss >> lhs;
        std::string tok;
        while (iss >> tok) rhs.push_back(tok);
        terminal = !NONTERMINALS.count(lhs);
    }
};

using NPtr     = std::shared_ptr<Node>;
using SymTable = std::map<std::string, std::string>;  // name → "long"/"long*"

struct ProcInfo {
    std::vector<std::string> paramTypes;   // in declaration order
};
using ProcTable = std::map<std::string, ProcInfo>;

struct SemanticError {};
void error() { throw SemanticError{}; }

NPtr readNode(const std::vector<std::string>& lines, int& pos) {
    auto node = std::make_shared<Node>(lines[pos++]);
    if (!node->terminal)
        for (const auto& sym : node->rhs) {
            if (sym == ".EMPTY") break;
            node->children.push_back(readNode(lines, pos));
        }
    return node;
}


// type → LONG → "long",  type → LONG STAR → "long*"
std::string typeStr(const NPtr& typeNode) {
    return (typeNode->rhs.size() >= 2 && typeNode->rhs[1] == "STAR") ? "long*" : "long";
}


// dcls → dcls dcl BECOMES {NUM|NULL} SEMI   children: [0]=dcls [1]=dcl [2]=BECOMES [3]=init [4]=SEMI
void collectDcls(const NPtr& dcls, SymTable& sym) {
    if (dcls->rhs.empty() || dcls->rhs[0] == ".EMPTY") return;
    collectDcls(dcls->children[0], sym);
    const NPtr& dcl     = dcls->children[1];
    const NPtr& initTok = dcls->children[3];
    std::string name   = dcl->children[1]->rhs[0];
    std::string declTy = typeStr(dcl->children[0]);
    std::string initTy = (initTok->lhs == "NUM") ? "long" : "long*";
    if (sym.count(name))  error();   // duplicate
    if (declTy != initTy) error();   // type mismatch with initialiser
    sym[name] = declTy;
}

// paramlist → dcl  |  dcl COMMA paramlist
void collectParamlist(const NPtr& plist, ProcInfo& info, SymTable& sym) {
    const NPtr& dcl = plist->children[0];
    std::string name = dcl->children[1]->rhs[0];
    std::string ty   = typeStr(dcl->children[0]);
    if (sym.count(name)) error();    // duplicate param
    info.paramTypes.push_back(ty);
    sym[name] = ty;
    if (plist->rhs.size() > 1)      // paramlist → dcl COMMA paramlist
        collectParamlist(plist->children[2], info, sym);
}

// params → .EMPTY  |  paramlist
void collectParams(const NPtr& params, ProcInfo& info, SymTable& sym) {
    if (params->rhs.empty() || params->rhs[0] == ".EMPTY") return;
    collectParamlist(params->children[0], info, sym);
}

// arglist → expr  |  expr COMMA arglist
void collectArgTypes(const NPtr& arglist, std::vector<std::string>& argTypes) {
    argTypes.push_back(arglist->children[0]->type);
    if (arglist->rhs.size() > 1)
        collectArgTypes(arglist->children[2], argTypes);
}


void collectProcs(const NPtr& procsNode, std::vector<NPtr>& result) {
    if (procsNode->rhs[0] == "main") {
        result.push_back(procsNode->children[0]);
    } else {
        result.push_back(procsNode->children[0]);
        collectProcs(procsNode->children[1], result);
    }
}

std::string getProcName(const NPtr& proc) {
    return (proc->lhs == "main") ? "wain" : proc->children[1]->rhs[0];
}

std::string annotate(const NPtr& node,
                     const SymTable& sym,
                     const std::set<std::string>& allProcNames,
                     const ProcTable& procTable) {
    for (auto& c : node->children)
        annotate(c, sym, allProcNames, procTable);

    if (node->terminal) {
        if      (node->lhs == "NUM")  node->type = "long";
        else if (node->lhs == "NULL") node->type = "long*";
        else if (node->lhs == "ID") {
            const std::string& name = node->rhs[0];
            auto it = sym.find(name);
            if (it != sym.end()) {
                node->type = it->second;           
            } else if (!allProcNames.count(name)) {
                error();
            }
        }
        return node->type;
    }

    const auto& lhs = node->lhs;
    const auto& rhs = node->rhs;

    if (lhs == "expr") {
        if (rhs.size() == 1) {
            node->type = node->children[0]->type;
        } else if (rhs.size() == 3 && rhs[1] == "PLUS") {
            const std::string& lty = node->children[0]->type;
            const std::string& rty = node->children[2]->type;
            if      (lty == "long"  && rty == "long")  node->type = "long";
            else if (lty == "long*" && rty == "long")  node->type = "long*";
            else if (lty == "long"  && rty == "long*") node->type = "long*";
            else error();
        } else if (rhs.size() == 3 && rhs[1] == "MINUS") {
            const std::string& lty = node->children[0]->type;
            const std::string& rty = node->children[2]->type;
            if      (lty == "long"  && rty == "long")  node->type = "long";
            else if (lty == "long*" && rty == "long")  node->type = "long*";
            else if (lty == "long*" && rty == "long*") node->type = "long";
            else error();
        }
    } else if (lhs == "term") {
        if (rhs.size() == 1) {
            node->type = node->children[0]->type;
        } else if (rhs.size() == 3) {
            if (node->children[0]->type != "long" || node->children[2]->type != "long") error();
            node->type = "long";
        }
    } else if (lhs == "factor") {
        if (rhs[0] == "NUM" || rhs[0] == "NULL") {
            node->type = node->children[0]->type;
        } else if (rhs[0] == "LPAREN") {
            node->type = node->children[1]->type;
        } else if (rhs[0] == "ID" && rhs.size() == 1) {
            // factor → ID  (variable reference)
            node->type = node->children[0]->type;
            if (node->type.empty()) error();  // procedure name used as value
        } else if (rhs[0] == "AMP") {
            if (node->children[1]->type != "long") error();
            node->type = "long*";
        } else if (rhs[0] == "STAR") {
            if (node->children[1]->type != "long*") error();
            node->type = "long";
        } else if (rhs[0] == "NEW") {
            // factor → NEW LONG LBRACK expr RBRACK
            if (node->children[3]->type != "long") error();
            node->type = "long*";
        } else if (rhs[0] == "ID" && rhs.size() >= 3) {
            // factor → ID LPAREN [arglist] RPAREN  
            std::string callee = node->children[0]->rhs[0];
            if (sym.count(callee)) error(); // local variable used as procedure call
            auto it = procTable.find(callee);
            if (it == procTable.end()) error(); // undeclared or call-before-declaration
            const auto& sig = it->second.paramTypes;
            std::vector<std::string> argTypes;
            if (rhs.size() == 4)
                collectArgTypes(node->children[2], argTypes);
            if (argTypes.size() != sig.size()) error();
            for (size_t i = 0; i < argTypes.size(); i++)
                if (argTypes[i] != sig[i]) error();
            node->type = "long";
        } else if (rhs[0] == "GETCHAR") {
            node->type = "long";
        }
    } else if (lhs == "lvalue") {
        if (rhs[0] == "ID") {
            node->type = node->children[0]->type;
            if (node->type.empty()) error();
        } else if (rhs[0] == "STAR") {
            if (node->children[1]->type != "long*") error();
            node->type = "long";
        } else if (rhs[0] == "LPAREN") {
            node->type = node->children[1]->type;
        }
    } else if (lhs == "statement") {
        if (rhs[0] == "lvalue") {
            if (node->children[0]->type != node->children[2]->type) error();
        } else if (rhs[0] == "PRINTLN" || rhs[0] == "PUTCHAR") {
            if (node->children[2]->type != "long") error();
        } else if (rhs[0] == "DELETE") {
            if (node->children[3]->type != "long*") error();
        }
    } else if (lhs == "test") {
        if (node->children[0]->type != node->children[2]->type) error();
    } else if (lhs == "procedure") {
        node->children[1]->type = "";
    }

    return node->type;
}

// output
bool isExprNode(const NPtr& n) {
    if (n->terminal)
        return n->lhs == "NUM" || n->lhs == "NULL" || (n->lhs == "ID" && !n->type.empty());
    return n->lhs == "expr" || n->lhs == "term" || n->lhs == "factor" || n->lhs == "lvalue";
}

void printTree(const NPtr& node) {
    std::cout << node->rule;
    if (isExprNode(node) && !node->type.empty())
        std::cout << " : " << node->type;
    std::cout << '\n';
    for (const auto& c : node->children)
        printTree(c);
}

int main() {
    try {
        std::vector<std::string> lines;
        std::string line;
        while (std::getline(std::cin, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (!line.empty()) lines.push_back(line);
        }
        if (lines.empty()) error();

        int pos = 0;
        NPtr root = readNode(lines, pos);
        NPtr procsNode = (root->lhs == "start") ? root->children[1] : root;

        std::vector<NPtr> procs;
        collectProcs(procsNode, procs);

        // pass 1
        std::set<std::string> allProcNames;
        for (const auto& proc : procs) {
            std::string name = getProcName(proc);
            if (allProcNames.count(name)) error();
            allProcNames.insert(name);
        }

        // pass 2
        ProcTable procTable;

        for (const auto& proc : procs) {
            std::string name = getProcName(proc);
            ProcInfo info;
            SymTable sym;

            if (proc->lhs == "main") {
                // main
                NPtr dcl1 = proc->children[3];
                NPtr dcl2 = proc->children[5];
                std::string n1 = dcl1->children[1]->rhs[0];
                std::string t1 = typeStr(dcl1->children[0]);
                std::string n2 = dcl2->children[1]->rhs[0];
                std::string t2 = typeStr(dcl2->children[0]);
                if (n1 == n2) error();
                if (t2 != "long") error();
                info.paramTypes = {t1, t2};
                sym[n1] = t1;
                sym[n2] = t2;
                collectDcls(proc->children[8], sym);
                procTable[name] = info;
                annotate(proc, sym, allProcNames, procTable);
                if (proc->children[11]->type != "long") error();
            } else {
                // procedure -> LONG ID LPAREN params RPAREN LBRACE dcls statements RETURN expr SEMI RBRACE
                collectParams(proc->children[3], info, sym);
                collectDcls(proc->children[6], sym);
                procTable[name] = info;   
                annotate(proc, sym, allProcNames, procTable);
                if (proc->children[9]->type != "long") error();
            }
        }

        printTree(root);
    } catch (const SemanticError&) {
        std::cerr << "ERROR\n";
        return 1;
    }
    return 0;
}
