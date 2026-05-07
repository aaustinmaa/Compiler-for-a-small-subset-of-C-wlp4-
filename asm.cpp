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
    Dot,
    DotA,
    ID,
    X,
    Xn,
    Xnn,
    Label,
    Xz, 
    Xzr,
    Zero,
    Hex,
    HexA,
    Neg,
    Int,
    Comma,
    LBrack,
    RBrack,
    Error
};

State nextState (State current, char c) {
    switch(current) {
        case State::Start:
            if (c == '.') {
                return State::Dot;
            } else if (is1to9(c)) {
                return State::Int;
            } else if (c == '-') {
                return State::Neg;
            } else if (c == ',') {
                return State::Comma;
            } else if (c == '[') {
                return State::LBrack;
            } else if (c == ']') {
                return State::RBrack;
            } else if (c == '0') {
                return State::Zero;
            } else if (c == 'x') {
                return State::X;
            } else if (isAlpha(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::Dot:
            if (isAlphaNum(c)) {
                return State::DotA;
            } else {
                return State::Error;
            }
        case State::DotA:
            if (isAlphaNum(c)) {
                return State::DotA;
            } else {
                return State::Error;
            }
        case State::ID:
            if (isAlphaNum(c)) {
                return State::ID;
            } else if (c == ':') {
                return State::Label;
            } else {
                return State::Error;
            }
        case State::X:
            if (c == 'z') {
                return State::Xz;
            } else if (is0to9(c)) {
                return State::Xn;
            } else if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::Xn:
            if (is0to9(c)) {
                return State::Xnn;
            } else if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::Xnn:
            if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::Xz:
            if (c == 'r') {
                return State::Xzr;
            } else if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::Xzr:
            if (isAlphaNum(c)) {
                return State::ID;
            } else {
                return State::Error;
            }
        case State::Zero:
            if (c == 'x') {
                return State::Hex;
            } else {
                return State::Error;
            }
        case State::Hex:
            if (isAtoF(c)) {
                return State::HexA;
            } else if (is0to9(c)) {
                return State::HexA;
            } else {
                return State::Error;
            }
        case State::HexA:
            if (isAtoF(c)) {
                return State::HexA;
            } else if (is0to9(c)) {
                return State::HexA;
            } else {
                return State::Error;
            }
        case State::Neg:
            if (is1to9(c)) {
                return State::Int;
            } else {
                return State::Error;
            }
        case State::Int:
            if (is0to9(c)) {
                return State::Int;
            } else {
                return State::Error;
            }
        default:
            return State::Error;
    }
    return State::Error;
}

std::string getTokenKind(State s) {
    switch(s) {
        case State::DotA:   return "DOTID";
        case State::ID:     return "ID";
        case State::Label:  return "LABEL";
        case State::X:      return "ID";     
        case State::Xz:     return "ID";     
        case State::Xn:     return "REG";    
        case State::Xnn:    return "REG";    
        case State::Xzr:    return "ZREG";   
        case State::Zero:   return "INT";    
        case State::Int:    return "INT";    
        case State::HexA:   return "HEXINT"; 
        case State::Comma:  return "COMMA";
        case State::LBrack: return "LBRACK";
        case State::RBrack: return "RBRACK";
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
  std::unordered_set<State> acceptingStates = {State::LBrack, State::RBrack, 
    State::Comma, State::DotA, State::ID, State::Label, State::Xzr, 
    State::Xnn, State::Zero, State::HexA, State::Int, State::X, State::Xn, State::Xz};

  /*  
  //std::map<std::pair<std::string, char>, std::string> transitions;
  std::getline(in, s); // Alphabet section (skip header)
  // Read characters or ranges separated by whitespace
  while(in >> s) {
    if (s == STATES) { 
      break; 
    } else {
      if (isChar(s)) {
        //// Variable 's[0]' is an alphabet symbol
      } else if (isRange(s)) {
        for(char c = s[0]; c <= s[2]; ++c) {
          //// Variable 'c' is an alphabet symbol
        }
      } 
    }
  }
    

  std::getline(in, s); // States section (skip header)
  // Read states separated by whitespace
  while(in >> s) {
    if (s == TRANSITIONS) { 
      break; 
    } else {
      static bool initial = true;
      bool accepting = false;
      if (s.back() == '!' && !isChar(s)) {
        accepting = true;
        s.pop_back();
      }
      //// Variable 's' contains the name of a state
      if (initial) {
        //// The state is initial
        initialState = s;
        initial = false;
      }
      if (accepting) {
        //// The state is accepting
        acceptingStates.insert(s);
      }
    }
  }

  std::getline(in, s); // Transitions section (skip header)
  // Read transitions line-by-line
  while(std::getline(in, s)) {
    if (s == INPUT) { 
      // Note: Since we're reading line by line, once we encounter the
      // input header, we will already be on the line after the header
      break; 
    } else {
      std::string fromState, symbols, toState;
      std::istringstream line(s);
      std::vector<std::string> lineVec;
      while(line >> s) {
        lineVec.push_back(s);
      }
      fromState = lineVec.front();
      toState = lineVec.back();
      for(int i = 1; i < lineVec.size()-1; ++i) {
        std::string s = lineVec[i];
        if (isChar(s)) {
          symbols += s;
        } else if (isRange(s)) {
          for(char c = s[0]; c <= s[2]; ++c) {
            symbols += c;
          }
        }
      }
      for ( char c : symbols ) {
        //// There is a transition from 'fromState' to 'toState' on 'c'
        transitions[{fromState, c}] = toState;
      }
    }
  }
    */

  // Input section (already skipped header)
 
  std::string input = "";
  /*
  char c;
  while (in >> std::noskipws >> c) {
    input += c;
  }

  while (!input.empty() && input.back() == '\n') {
    input.pop_back();
  }    
  if (s == EMPTY) {
    input = "";
  }
  */
  while (getline(in, input)) {
    State currentState = initialState;
    //State nextState = initialState;
    std::string output = "";

    for (int i = 0; i < input.length(); ++i) {      
        if (currentState == State::Start && isspace(input[i])) {
            continue; 
        }

        if (nextState(currentState, input[i]) == State::Error && !output.empty()) {
            if (acceptingStates.contains(currentState)) {
                std::cout << getTokenKind(currentState) << " " << output << std::endl;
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
            std::cout << getTokenKind(currentState) << " " << output << std::endl;
        } else {
            std::cerr << "ERROR" << std::endl;
            return 0;
        }    
    }
}
}

