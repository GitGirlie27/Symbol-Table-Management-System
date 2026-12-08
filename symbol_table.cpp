/*
 * Symbol Table Management System for MiniC
 * Course  : CS-415 Compiler Construction
 *
 * Features: hash-table symbol table, nested scopes, functions, type checking,
 *           syntax error recovery and three-address code (quadruples).
 *
 * Build   : g++ -std=c++11 symbol_table.cpp -o symbol_table.exe
 * Run     : .\symbol_table.exe
 */
#include <iostream>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>
#include <list>
#include <cctype>
#include <iomanip>
#include <algorithm>
using namespace std;

// ---------- Data structures ----------
struct Symbol {
    string name, kind, type, value, scope;
    int level, offset, line;
    bool active;
    vector<string> params;
};

struct Token {
    string text;
    int line;
};

struct Quad {
    string op, a, b, res;
};

// ---------- Symbol table: hash table with chaining and scopes ----------
class SymbolTable {
    vector<list<Symbol>> table = vector<list<Symbol>>(10);
    vector<string> names = {"global"};
    vector<int> offsets = {0};
    int blocks = 0;

    int hashOf(const string &n) {
        int s = 0;
        for (unsigned char c : n)
            s += c;
        return s % 10;
    }

  public:
    void clear() {
        *this = SymbolTable();
    }

    void enterScope(string name = "") {
        names.push_back(name.empty() ? "block" + to_string(++blocks) : name);
        offsets.push_back(0);
    }

    void exitScope() {
        cout << "\nClosing scope " << names.back() << ":\n";
        display(names.back());
        for (auto &b : table)
            for (auto &s : b)
                if (s.scope == names.back())
                    s.active = false;
        names.pop_back();
        offsets.pop_back();
    }

    Symbol *find(const string &n, const string &scope) {
        for (auto &s : table[hashOf(n)])
            if (s.active && s.name == n && s.scope == scope)
                return &s;
        return nullptr;
    }

    Symbol *lookup(const string &n) { // innermost scope first
        for (int i = names.size() - 1; i >= 0; i--)
            if (Symbol *s = find(n, names[i]))
                return s;
        return nullptr;
    }

    Symbol *insert(const string &n, const string &kind, const string &type, int line,
                   string scope = "") {
        int level = names.size() - 1, offset = 0;
        bool automatic = scope.empty();
        if (automatic)
            scope = names.back();
        else
            level = scope == "global" ? 0 : 1;
        if (find(n, scope))
            return nullptr;
        if (automatic && kind != "function") {
            offset = offsets.back();
            offsets.back() += type == "bool" ? 1 : 4;
        }
        auto &b = table[hashOf(n)];
        b.push_back({n, kind, type, "-", scope, level, offset, line, true, {}});
        return &b.back();
    }

    bool erase(const string &n, const string &scope) {
        Symbol *s = find(n, scope);
        if (s)
            s->active = false;
        return s;
    }

    // Print all symbols, or only those belonging to one scope
    void display(const string &only = "") {
        const string border(78, '-');
        cout << border << '\n' << left;
        row("Name", "Kind", "Type", "Value", "Scope", "Level", "Offset", "Line");
        cout << border << '\n';
        for (auto &bucket : table)
            for (auto &s : bucket)
                if (only.empty() || s.scope == only)
                    row(s.name, s.kind, s.type, s.value, s.scope, to_string(s.level),
                        to_string(s.offset), to_string(s.line));
        cout << border << '\n';
    }

  private:
    static void row(const string &a, const string &b, const string &c, const string &d,
                    const string &e, const string &f, const string &g, const string &h) {
        cout << setw(14) << a << setw(10) << b << setw(8) << c << setw(12) << d
             << setw(12) << e << setw(7) << f << setw(8) << g << h << '\n';
    }
};

// ---------- Scanner, parser, type checker and code generator ----------
class Compiler {
    SymbolTable &symbols;
    vector<Token> tokens;
    size_t pos = 0;
    vector<Quad> code;
    int errors = 0, temps = 0, labels = 0;

    struct Value {
        string type, place;
    };

    void error(int line, const string &m) {
        cout << "Line " << line << ": " << m << '\n';
        errors++;
    }

    string peek(int k = 0) {
        return pos + k < tokens.size() ? tokens[pos + k].text : "";
    }

    int line() {
        return tokens.empty() ? 1 : tokens[min(pos, tokens.size() - 1)].line;
    }

    string next() {
        string s = peek();
        if (pos < tokens.size())
            pos++;
        return s;
    }

    bool accept(const string &s) {
        if (peek() != s)
            return false;
        pos++;
        return true;
    }

    void expect(const string &s) {
        if (!accept(s))
            throw "expected '" + s + "'";
    }

    static bool isType(const string &s) {
        return s == "int" || s == "float" || s == "bool";
    }

    static bool isName(const string &s) {
        return !s.empty() && (isalpha((unsigned char)s[0]) || s[0] == '_') &&
               !isType(s) && s != "if" && s != "else" && s != "while" && s != "return" &&
               s != "true" && s != "false";
    }

    void emit(string op, string a, string b, string r) {
        code.push_back({op, a, b, r});
    }

    string place(Symbol *s) {
        return s->scope == "global" ? s->name : s->name + "@" + s->scope;
    }

    void check(const string &to, const string &from, int lineNo) {
        if (to == "?" || from == "?" || to == from || (to == "float" && from == "int"))
            return;
        error(lineNo, "type mismatch: cannot assign " + from + " to " + to);
    }

    // Split the source text into tokens
    void scan(const string &src) {
        int lineNo = 1;
        size_t i = 0, n = src.size();
        while (i < n) {
            unsigned char c = src[i];
            size_t start = i;
            if (c == '\n') {
                lineNo++;
                i++;
            } else if (isspace(c))
                i++;
            else if (src.compare(i, 2, "//") == 0) {
                while (i < n && src[i] != '\n')
                    i++;
            } else if (src.compare(i, 2, "/*") == 0) {
                size_t end = src.find("*/", i + 2);
                if (end == string::npos) {
                    error(lineNo, "unterminated comment");
                    break;
                }
                for (; i < end; i++)
                    if (src[i] == '\n')
                        lineNo++;
                i += 2;
            } else if (isalnum(c) || c == '_') {
                while (i < n &&
                       (isalnum((unsigned char)src[i]) || src[i] == '_' || src[i] == '.'))
                    i++;
                string w = src.substr(start, i - start);
                bool dot = w.find('.') != string::npos;
                bool badNum =
                    isdigit(c) && (w.find_first_not_of("0123456789.") != string::npos ||
                                   w.find('.') != w.rfind('.') || w.back() == '.');
                if (badNum || (!isdigit(c) && dot))
                    error(lineNo, "invalid token '" + w + "'");
                else
                    tokens.push_back({w, lineNo});
            } else if (string("=<>!").find(c) != string::npos && i + 1 < n &&
                       src[i + 1] == '=') {
                tokens.push_back({src.substr(i, 2), lineNo});
                i += 2;
            } else if (string("+-*/=<>(){};,").find(c) != string::npos) {
                tokens.push_back({string(1, c), lineNo});
                i++;
            } else {
                error(lineNo, string("invalid character '") + (char)c + "'");
                i++;
            }
        }
    }

    Value binary(const Value &a, const string &op, const Value &b, bool relation,
                 int lineNo) {
        if (a.type == "bool" || b.type == "bool")
            error(lineNo, "bool used with operator " + op);
        string r = "t" + to_string(++temps);
        emit(op, a.place, b.place, r);
        string type = relation                                   ? "bool"
                      : (a.type == "float" || b.type == "float") ? "float"
                      : (a.type == "?" || b.type == "?")         ? "?"
                                                                 : "int";
        return {type, r};
    }

    Value expr() {
        Value v = sum();
        string o = peek();
        if (o == "<" || o == ">" || o == "<=" || o == ">=" || o == "==" || o == "!=") {
            int lineNo = line();
            pos++;
            v = binary(v, o, sum(), true, lineNo);
        }
        return v;
    }

    Value sum() {
        Value v = term();
        while (peek() == "+" || peek() == "-") {
            int lineNo = line();
            string o = next();
            v = binary(v, o, term(), false, lineNo);
        }
        return v;
    }

    Value term() {
        Value v = factor();
        while (peek() == "*" || peek() == "/") {
            int lineNo = line();
            string o = next();
            v = binary(v, o, factor(), false, lineNo);
        }
        return v;
    }

    Value factor() {
        int lineNo = line();
        string s = peek();
        if (accept("(")) {
            Value v = expr();
            expect(")");
            return v;
        }
        if (s == "true" || s == "false") {
            pos++;
            return {"bool", s};
        }
        if (!s.empty() && isdigit((unsigned char)s[0])) {
            pos++;
            return {s.find('.') != string::npos ? "float" : "int", s};
        }
        if (!isName(s))
            throw string("expression expected");
        pos++;
        Symbol *sym = symbols.lookup(s);
        if (!sym)
            error(lineNo, "undeclared identifier '" + s + "'");
        if (accept("(")) { // function call
            vector<Value> args;
            if (peek() != ")")
                do
                    args.push_back(expr());
                while (accept(","));
            expect(")");
            if (sym && sym->kind != "function")
                error(lineNo, s + " is not a function");
            else if (sym && args.size() != sym->params.size())
                error(lineNo, "wrong number of arguments for " + s);
            else if (sym)
                for (size_t i = 0; i < args.size(); i++)
                    check(sym->params[i], args[i].type, lineNo);
            for (auto &a : args)
                emit("param", a.place, "", "");
            string r = "t" + to_string(++temps);
            emit("call", s, to_string(args.size()), r);
            return {sym ? sym->type : "?", r};
        }
        if (sym && sym->kind == "function")
            error(lineNo, "function " + s + " used as a variable");
        return {sym ? sym->type : "?", sym ? place(sym) : s};
    }

    void declare(const string &type, string name, int lineNo) {
        while (true) {
            if (!isName(name))
                throw string("variable name expected");
            Symbol *s = symbols.insert(name, "var", type, lineNo);
            if (!s)
                error(lineNo, "duplicate declaration of '" + name + "'");
            if (accept("=")) {
                Value v = expr();
                check(type, v.type, lineNo);
                if (s) {
                    s->value = v.place;
                    emit("=", v.place, "", place(s));
                }
            }
            if (!accept(","))
                break;
            lineNo = line();
            name = next();
        }
        expect(";");
    }

    void function(const string &type, const string &name, int lineNo) {
        Symbol *f = symbols.insert(name, "function", type, lineNo);
        if (!f)
            error(lineNo, "duplicate declaration of '" + name + "'");
        emit("func", name, "", "");
        symbols.enterScope(f ? name : "");
        expect("(");
        if (peek() != ")")
            do {
                string pt = next(), pn = next();
                if (!isType(pt) || !isName(pn))
                    throw string("bad parameter");
                if (!symbols.insert(pn, "param", pt, line()))
                    error(line(), "duplicate parameter " + pn);
                if (f)
                    f->params.push_back(pt);
            } while (accept(","));
        expect(")");
        expect("{");
        while (!peek().empty() && peek() != "}")
            statement(type);
        if (!accept("}"))
            error(line(), "missing '}'");
        symbols.exitScope();
    }

    // Parse one statement and update the symbol table
    void statement(const string &returns) {
        size_t start = pos;
        try {
            int lineNo = line();
            if (isType(peek())) {
                string type = next();
                lineNo = line();
                string name = next();
                if (peek() == "(") {
                    if (!returns.empty())
                        throw string("function not allowed here");
                    function(type, name, lineNo);
                } else
                    declare(type, name, lineNo);
            } else if (accept("{")) {
                symbols.enterScope();
                while (!peek().empty() && peek() != "}")
                    statement(returns.empty() ? "?" : returns);
                if (!accept("}"))
                    error(line(), "missing '}'");
                symbols.exitScope();
            } else if (accept("if")) {
                expect("(");
                Value c = expr();
                expect(")");
                string other = "L" + to_string(++labels), end = "L" + to_string(++labels);
                emit("ifFalse", c.place, "", other);
                statement(returns.empty() ? "?" : returns);
                emit("goto", "", "", end);
                emit("label", "", "", other);
                if (accept("else"))
                    statement(returns.empty() ? "?" : returns);
                emit("label", "", "", end);
            } else if (accept("while")) {
                string top = "L" + to_string(++labels), end = "L" + to_string(++labels);
                emit("label", "", "", top);
                expect("(");
                Value c = expr();
                expect(")");
                emit("ifFalse", c.place, "", end);
                statement(returns.empty() ? "?" : returns);
                emit("goto", "", "", top);
                emit("label", "", "", end);
            } else if (accept("return")) {
                Value v = expr();
                expect(";");
                if (!returns.empty())
                    check(returns, v.type, lineNo);
                emit("return", v.place, "", "");
            } else if (isName(peek()) && peek(1) == "=") {
                string name = next();
                pos++;
                Symbol *s = symbols.lookup(name);
                if (!s)
                    error(lineNo, "undeclared identifier '" + name + "'");
                else if (s->kind == "function")
                    error(lineNo, "cannot assign to function " + name);
                Value v = expr();
                expect(";");
                if (s && s->kind != "function") {
                    check(s->type, v.type, lineNo);
                    s->value = v.place;
                    emit("=", v.place, "", place(s));
                }
            } else if (isName(peek()) && peek(1) == "(") {
                expr();
                expect(";");
            } else
                throw string("unexpected '" + peek() + "'");
        } catch (const string &m) { // panic-mode recovery
            error(line(), "syntax error: " + m);
            if (pos == start)
                pos++;
            while (!peek().empty() && peek() != ";" && peek() != "}")
                pos++;
            accept(";");
        }
    }

  public:
    Compiler(SymbolTable &table) : symbols(table) {
    }

    void run(const string &file) {
        ifstream in(file);
        if (!in) {
            cout << "Could not open " << file << '\n';
            return;
        }
        string src((istreambuf_iterator<char>(in)), istreambuf_iterator<char>());
        symbols.clear();
        scan(src);
        while (pos < tokens.size())
            statement("");
        cout << "\nTotal errors: " << errors << '\n';
        if (errors)
            return;
        cout << "\nTHREE-ADDRESS CODE (QUADRUPLES)\n" << left;
        cout << setw(10) << "Op" << setw(14) << "Arg1" << setw(14) << "Arg2"
             << "Result\n"
             << string(46, '-') << '\n';
        for (auto &q : code)
            cout << setw(10) << q.op << setw(14) << q.a << setw(14) << q.b << q.res
                 << '\n';
    }
};

// ---------- Menu ----------
int main() {
    SymbolTable symbols;
    string c, name, type, scope, value;
    while (true) {
        cout << "\n========================================\n"
             << "    SYMBOL TABLE MANAGEMENT SYSTEM\n"
             << "========================================\n"
             << "  1. Insert variable\n"
             << "  2. Search variable\n"
             << "  3. Update variable\n"
             << "  4. Delete variable\n"
             << "  5. Display symbol table\n"
             << "  6. Read MiniC file\n"
             << "  7. Exit\n"
             << "Enter your choice: ";
        if (!(cin >> c) || c == "7")
            break;
        if (c == "5")
            symbols.display();
        else if (c == "6") {
            cout << "File name: ";
            cin >> ws;
            getline(cin, name);
            Compiler(symbols).run(name);
        } else if (c >= "1" && c <= "4" && c.size() == 1) {
            cout << "Name: ";
            cin >> name;
            cout << "Scope (global/block1/function name): ";
            cin >> scope;
            if (c == "1") {
                cout << "Type and value: ";
                cin >> type >> value;
                Symbol *s = symbols.insert(name, "var", type, 0, scope);
                if (s)
                    s->value = value;
                cout << (s ? "Inserted\n" : "Duplicate declaration\n");
            } else if (c == "4")
                cout << (symbols.erase(name, scope) ? "Deleted\n" : "Not found\n");
            else if (Symbol *s = symbols.find(name, scope)) {
                if (c == "3") {
                    cout << "New value: ";
                    cin >> s->value;
                }
                cout << s->name << " " << s->type << " value=" << s->value
                     << " level=" << s->level << '\n';
            } else
                cout << "Not found (closed scopes are not searchable)\n";
        } else
            cout << "Invalid choice\n";
    }
}