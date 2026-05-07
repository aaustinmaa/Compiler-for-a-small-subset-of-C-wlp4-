#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <unordered_set>
#include <map>
#include <cctype>

/*
const std::string ALPHABET    = ".ALPHABET";
const std::string STATES      = ".STATES";
const std::string TRANSITIONS = ".TRANSITIONS";
const std::string INPUT       = ".INPUT";
const std::string EMPTY       = ".EMPTY";
*/

bool isChar(std::string s) {
    return s.length() == 1;
}
bool isRange(std::string s) {
return s.length() == 3 && s[1] == '-';
}
bool is1to9(char c) {
    return c >= '1' && c <= '9';
}
bool is0to9(char c) {
    return c >= '0' && c <= '9';
}
bool isAtoF(char c) {
    return (c >= 'A' && c <= 'F') || (c >= 'a' && c <= 'f');
}
bool isAlpha(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

bool isAlphaNum(char c) {
    return is0to9(c) || isAlpha(c);
}
  
enum class State {
    Start,
    ID,
    Num,
    Zero,
    R,
    Re,
    Ret,
    Retu,
    Retur,
    Return,
    LParen,
    RParen,
    LBrace,
    RBrace,
    I,
    If,
    E,
    El,
    Els,
    Else,
    W,
    Wh,
    Whi,
    Whil,
    While,
    Wa,
    Wai,
    Wain,
    P,
    Pr,
    Pri,
    Prin,
    Print,
    Printl,
    Println,
    Pu,
    Put,
    Putc,
    Putch,
    Putcha,
    Putchar,
    G,
    Ge,
    Get,
    Getc,
    Getch,
    Getcha,
    Getchar,
    Becomes,
    L,
    Lo,
    Lon,
    Long,
    Eq,
    Not,
    NeSym,
    Lt,
    Gt,
    Le,
    GeSym,
    Plus,
    Minus,
    Star,
    Slash,
    Pct,
    Comma,
    Semi,
    N,
    Ne,
    New,
    BigN,
    Nu,
    Nul,
    Null,
    D,
    De,
    Del,
    Dele,
    Delet,
    Delete,
    LBrack,
    RBrack,
    Amp,
    Error
};

State nextState (State current, char c) {
    switch(current) {
        case State::Start:
            if (is1to9(c)) {
                return State::Num;
            } else if (c == '0') {
                return State::Zero;
            } else if (c == '(') {
                return State::LParen;
            } else if (c == ')') {
                return State::RParen;
            } else if (c == '{') {
                return State::LBrace;
            } else if (c == '}') {
                return State::RBrace;
            } else if (c == 'r') {
                return State::R;
            } else if (c == 'i') {
                return State::I;
            } else if (c == 'e') {
                return State::E;
            } else if (c == 'w') {
                return State::W;
            } else if (c == 'p') {
                return State::P;
            } else if (c == 'g') {
                return State::G;
            } else if (c == '=') {
                return State::Becomes;
            } else if (c == 'l') {
                return State::L;
            } else if (c == '!') {
                return State::Not;
            } else if (c == '<') {
                return State::Lt;
            } else if (c == '>') {
                return State::Gt;
            } else if (c == '-') {
                return State::Minus;
            } else if (c == '+') {
                return State::Plus;
            } else if (c == '*') {
                return State::Star;
            } else if (c == '/') {
                return State::Slash;
            } else if (c == '%') {
                return State::Pct;
            } else if (c == ',') {
                return State::Comma;
            } else if (c == ';') {
                return State::Semi;
            } else if (c == 'n') {
                return State::N;
            } else if (c == 'd') {
                return State::D;
            } else if (c == '[') {
                return State::LBrack;
            } else if (c == ']') {
                return State::RBrack;
            } else if (c == '&') {
                return State::Amp;
            } else if (c == 'N') {
                return State::BigN;
            } else if (isAlpha(c)) {
                return State::ID;
            } else {
                return State::Error;
            }

        case State::ID:
            if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }

        case State::Num:
            if (is0to9(c)) {
                return State::Num;
            } else {
                return State::Error;
            }

        case State::R:
            if (c == 'e') {
                return State::Re;
            } else if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        
        case State::Re:
            if (c == 't') {
                return State::Ret;
            } else if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::Ret:
            if (c == 'u') {
                return State::Retu;
            } else if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::Retu:
            if (c == 'r') {
                return State::Retur;
            } else if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::Retur:
            if (c == 'n') {
                return State::Return;
            } else if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::Return:
            if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::I:
            if (c == 'f') {
                return State::If;
            } else if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::If:
            if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }

        case State::E:
            if (c == 'l') {
                return State::El;
            } else if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::El:
            if (c == 's') {
                return State::Els;
            } else if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::Els:
            if (c == 'e') {
                return State::Else;
            } else if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::Else:
            if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }

        case State::W:
            if (c == 'h') {
                return State::Wh;
            } else if (c == 'a') {
                return State::Wa;
            } else if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::Wh:
            if (c == 'i') {
                return State::Whi;
            } else if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::Whi:
            if (c == 'l') {
                return State::Whil;
            } else if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::Whil:
            if (c == 'e') {
                return State::While;
            } else if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::While:
            if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::Wa:
            if (c == 'i') {
                return State::Wai;
            } else if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::Wai:
            if (c == 'n') {
                return State::Wain;
            } else if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::Wain:
            if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::P:
            if (c == 'r') {
                return State::Pr;
            } else if (c == 'u') {
                return State::Pu;
            } else if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::Pr:
            if (c == 'i') {
                return State::Pri;
            } else if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::Pri:
            if (c == 'n') {
                return State::Prin;
            } else if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::Prin:
            if (c == 't') {
                return State::Print;
            } else if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::Print:
            if (c == 'l') {
                return State::Printl;
            } else if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::Printl:
            if (c == 'n') {
                return State::Println;
            } else if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::Println:
            if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::Pu:
            if (c == 't') {
                return State::Put;
            } else if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::Put:
            if (c == 'c') {
                return State::Putc;
            } else if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::Putc:
            if (c == 'h') {
                return State::Putch;
            } else if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::Putch:
            if (c == 'a') {
                return State::Putcha;
            } else if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::Putcha:
            if (c == 'r') {
                return State::Putchar;
            } else if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::Putchar:
            if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::G:
            if (c == 'e') {
                return State::Ge;
            } else if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::Ge:
            if (c == 't') {
                return State::Get;
            } else if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::Get:
            if (c == 'c') {
                return State::Getc;
            } else if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::Getc:
            if (c == 'h') {
                return State::Getch;
            } else if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::Getch:
            if (c == 'a') {
                return State::Getcha;
            } else if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::Getcha:
            if (c == 'r') {
                return State::Getchar;
            } else if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::Getchar:
            if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::Becomes:
            if (c == '=') {
                return State::Eq;
            } else {
                return State::Error;
            }

        case State::L:
            if (c == 'o') {
                return State::Lo;
            } else if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::Lo:
            if (c == 'n') {
                return State::Lon;
            } else if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::Lon:
            if (c == 'g') {
                return State::Long;
            } else if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::Long:
            if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::Not:
            if (c == '=') {
                return State::NeSym;
            } else {
                return State::Error;
            }

        case State::Lt:
            if (c == '=') {
                return State::Le;
            } else {
                return State::Error;
            }
        case State::Gt:
            if (c == '=') {
                return State::GeSym;
            } else {
                return State::Error;
            }

        case State::N:
            if (c == 'e') {
                return State::Ne;
            } else if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }

        case State::Ne:
            if (c == 'w') {
                return State::New;
            } else if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }

        case State::New:
            if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }

        case State::BigN:
            if (c == 'U') {
                return State::Nu;
            } else if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::Nu:
            if (c == 'L') {
                return State::Nul;
            } else if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::Nul:
            if (c == 'L') {
                return State::Null;
            } else if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::Null:
            if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }

        case State::D:
            if (c == 'e') {
                return State::De;
            } else if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::De:
            if (c == 'l') {
                return State::Del;
            } else if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::Del:
            if (c == 'e') {
                return State::Dele;
            } else if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::Dele:
            if (c == 't') {
                return State::Delet;
            } else if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::Delet:
            if (c == 'e') {
                return State::Delete;
            } else if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::Delete:
            if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        default:
            return State::Error;
    }
}
std::string getTokenKind(State s) {
    switch(s) {
        case State::ID: return "ID";
        case State::Num: return "NUM";    
        case State::Zero: return "NUM";    
        case State::LParen: return "LPAREN";
        case State::RParen: return "RPAREN";
        case State::LBrace: return "LBRACE";
        case State::RBrace: return "RBRACE";
        case State::Return: return "RETURN";
        case State::If: return "IF";
        case State::Else: return "ELSE";
        case State::While: return "WHILE";
        case State::Println: return "PRINTLN";
        case State::Putchar: return "PUTCHAR";
        case State::Getchar: return "GETCHAR";
        case State::Wain: return "WAIN";
        case State::Becomes: return "BECOMES";
        case State::Long: return "LONG";
        case State::Eq: return "EQ";
        case State::NeSym: return "NE";
        case State::Lt: return "LT";
        case State::Gt: return "GT";
        case State::Le: return "LE";
        case State::GeSym: return "GE";
        case State::Plus: return "PLUS";
        case State::Minus: return "MINUS";
        case State::Star: return "STAR";
        case State::Slash: return "SLASH";
        case State::Pct: return "PCT";
        case State::Comma: return "COMMA";
        case State::Semi: return "SEMI";
        case State::New: return "NEW";
        case State::Delete: return "DELETE";
        case State::LBrack: return "LBRACK";
        case State::RBrack: return "RBRACK";
        case State::Amp: return "AMP";
        case State::Null: return "NULL";
        case State::BigN: return "ID";
        case State::Nu: return "ID";
        case State::Nul: return "ID";
        case State::R: return "ID";
        case State::Re: return "ID";
        case State::Ret: return "ID";
        case State::Retu: return "ID";
        case State::Retur: return "ID";
        case State::I: return "ID";
        case State::E: return "ID";
        case State::El: return "ID";
        case State::Els: return "ID";
        case State::W: return "ID";
        case State::Wh: return "ID";
        case State::Whi: return "ID";
        case State::Whil: return "ID";
        case State::Wa: return "ID";
        case State::Wai: return "ID";
        case State::P: return "ID";
        case State::Pr: return "ID";
        case State::Pri: return "ID";
        case State::Prin: return "ID";
        case State::Print: return "ID";
        case State::Printl: return "ID";
        case State::Pu: return "ID";
        case State::Put: return "ID";
        case State::Putc: return "ID";
        case State::Putch: return "ID";
        case State::Putcha: return "ID";
        case State::G: return "ID";
        case State::Ge: return "ID";
        case State::Get: return "ID";
        case State::Getc: return "ID";
        case State::Getch: return "ID";
        case State::Getcha: return "ID";
        case State::L: return "ID";
        case State::Lo: return "ID";
        case State::Lon: return "ID";
        case State::N: return "ID";
        case State::Ne: return "ID";
        case State::D: return "ID";
        case State::De: return "ID";
        case State::Del: return "ID";
        case State::Dele: return "ID";
        case State::Delet: return "ID";
        default: return "";
    }
}

// Locations in the program that you should modify to store the
// DFA information have been marked with four-slash comments:
//// (Four-slash comment)
int main() {
  std::istream& in = std::cin;
  std::string s;
  State initialState = State::Start;
  std::unordered_set<State> acceptingStates = {State::ID, State::Num, State::Zero, State::LParen, 
    State::RParen, State::LBrace, State::RBrace, State::Return, State::If, State::Else, State::While, 
    State::Println, State::Putchar, State::Getchar, State::Wain, State::Becomes, State::Long, State::Eq, 
    State::NeSym, State::Lt, State::Gt, State::Le, State::GeSym, State::Plus, State::Minus, State::Star, 
    State::Slash, State::Pct, State::Comma, State::Semi, State::New, State::Delete, State::LBrack, State::RBrack, 
    State::Amp, State::Null, State::BigN, State::Nu, State::Nul, State::R, State::Re, State::Ret, State::Retu, 
    State::Retur, State::I, State::E, State::El, State::Els, State::W, State::Wh, State::Whi, State::Whil, 
    State::Wa, State::Wai, State::P, State::Pr, State::Pri, State::Prin, State::Print, State::Printl, State::Pu, 
    State::Put, State::Putc, State::Putch, State::Putcha, State::G, State::Ge, State::Get, State::Getc, 
    State::Getch, State::Getcha, State::L, State::Lo, State::Lon, State::N, State::Ne, State::D, State::De, 
    State::Del, State::Dele, State::Delet};
  std::string input = "";

  while (getline(in, input)) {
    State currentState = initialState;
    //State nextState = initialState;
    std::string output = "";

    for (int i = 0; i < input.length(); ++i) {      
        if (currentState == State::Start && isspace(input[i])) {
            continue; 
        }
        if (currentState == State::Start && input[i] == '/' && i + 1 < input.length() && input[i + 1] == '/') {
            break;
        }

        if (nextState(currentState, input[i]) == State::Error && !output.empty()) {
            if (acceptingStates.contains(currentState)) {

                std::string kind = getTokenKind(currentState);
                if (kind == "") {
                    std::cerr << "ERROR" << std::endl;
                    return 0;
                }
                if (kind == "NUM") {
                    try {
                        std::stoll(output);
                    } catch (...) {
                        std::cerr << "ERROR" << std::endl;
                        return 0; 
                    }
                }
                std::cout << kind << " " << output << std::endl;
                currentState = initialState;
                output = "";
                --i;
            } else {
                //std::cerr << "Error: Invalid state transition!" << std::endl;
                std::cerr << "ERROR" << std::endl;
                return 0;
            }
        } else {
            output += input[i];
            currentState = nextState(currentState, input[i]);
        }
    }
    if (!output.empty()) {
        if (acceptingStates.contains(currentState)) {      
            std::string kind = getTokenKind(currentState);
            if (kind == "NUM") {
                try {
                    std::stoll(output);
                } catch (...) {
                    std::cerr << "ERROR" << std::endl;
                    return 0; 
                }
            }
            std::cout << kind << " " << output << std::endl;
        } else {
            std::cerr << "ERROR" << std::endl;
            return 0;
        }    
    }
}
}

