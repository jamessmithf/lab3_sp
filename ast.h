#ifndef AST_H
#define AST_H

#include <iostream>
#include <vector>
#include <string>
#include <sstream>

using namespace std;

// --- Глобальні змінні для генерації коду ---
static vector<string> program;
static int labelCounter = 0;

static string newLabel() {
    return "L" + to_string(labelCounter++);
}

static void emit(string op, string arg = "") {
    if (arg.empty()) program.push_back(op);
    else program.push_back(op + " " + arg);
}

// --- Базові класи ---
class ASTNode {
public:
    virtual ~ASTNode() {}
    virtual string toJSON() const = 0;
    virtual void codegen() = 0;
};

class Expression : public ASTNode {};
class Statement : public ASTNode {};

// --- Вирази ---

class NumberExpr : public Expression {
    float value;
public:
    NumberExpr(float v) : value(v) {}
    // Повний JSON
    string toJSON() const override { return "{\"type\": \"Number\", \"value\": " + to_string(value) + "}"; }
    void codegen() override { emit("PUSH", to_string(value)); }
};

class VarExpr : public Expression {
    string name;
public:
    VarExpr(const char* n) : name(n) {}
    // Повний JSON
    string toJSON() const override { return "{\"type\": \"Variable\", \"name\": \"" + name + "\"}"; }
    void codegen() override { emit("LOAD", name); }
};

class BinaryExpr : public Expression {
    string op;
    Expression* left;
    Expression* right;
public:
    BinaryExpr(Expression* l, string o, Expression* r) : left(l), op(o), right(r) {}
    // Повний JSON
    string toJSON() const override {
        return "{\"type\": \"BinaryExpr\", \"op\": \"" + op + "\", \"left\": " + left->toJSON() + ", \"right\": " + right->toJSON() + "}";
    }
    void codegen() override {
        left->codegen();
        right->codegen();
        if (op == "+") emit("ADD");
        else if (op == "-") emit("SUB");
        else if (op == "*") emit("MUL");
        else if (op == "/") emit("DIV");
        else if (op == ">") emit("GT");
        else if (op == "<") emit("LT");
        else if (op == "==") emit("EQ");
    }
};

// --- Інструкції ---

class Block : public Statement {
public:
    vector<Statement*> statements;
    void addStatement(Statement* stmt) { statements.push_back(stmt); }
    
    string toJSON() const override {
        string json = "{\"type\": \"Block\", \"children\": [";
        for (size_t i = 0; i < statements.size(); ++i) {
            json += statements[i]->toJSON();
            if (i < statements.size() - 1) json += ", ";
        }
        json += "]}";
        return json;
    }

    void codegen() override {
        for (auto stmt : statements) stmt->codegen();
    }
};

class Declaration : public Statement {
    string type, name;
    Expression* initExpr;
public:
    Declaration(string t, string n, Expression* e = nullptr) : type(t), name(n), initExpr(e) {}
    
    // ПОВЕРНУЛИ ПОВНИЙ JSON
    string toJSON() const override {
        string json = "{\"type\": \"Declaration\", \"varType\": \"" + type + "\", \"name\": \"" + name + "\"";
        if (initExpr) {
            json += ", \"init\": " + initExpr->toJSON();
        }
        json += "}";
        return json;
    }

    void codegen() override {
        if (initExpr) {
            initExpr->codegen();
            emit("STORE", name);
        } else {
            emit("PUSH", "0");
            emit("STORE", name);
        }
    }
};

class Assignment : public Statement {
    string name;
    Expression* expr;
public:
    Assignment(string n, Expression* e) : name(n), expr(e) {}
    
    // ПОВЕРНУЛИ ПОВНИЙ JSON
    string toJSON() const override {
        return "{\"type\": \"Assignment\", \"name\": \"" + name + "\", \"value\": " + expr->toJSON() + "}";
    }

    void codegen() override {
        expr->codegen();
        emit("STORE", name);
    }
};

class IfStatement : public Statement {
    Expression* condition;
    Statement* thenBranch;
    Statement* elseBranch;
public:
    IfStatement(Expression* c, Statement* t, Statement* e = nullptr) : condition(c), thenBranch(t), elseBranch(e) {}
    
    // ПОВЕРНУЛИ ПОВНИЙ JSON
    string toJSON() const override {
        string json = "{\"type\": \"If\", \"condition\": " + condition->toJSON() + ", \"then\": " + thenBranch->toJSON();
        if (elseBranch) {
            json += ", \"else\": " + elseBranch->toJSON();
        }
        json += "}";
        return json;
    }

    void codegen() override {
        string labelElse = newLabel();
        string labelEnd = newLabel();
        condition->codegen();
        emit("JZ", labelElse);
        thenBranch->codegen();
        emit("JMP", labelEnd);
        emit("LABEL", labelElse);
        if (elseBranch) elseBranch->codegen();
        emit("LABEL", labelEnd);
    }
};

class WhileStatement : public Statement {
    Expression* condition;
    Statement* body;
public:
    WhileStatement(Expression* c, Statement* b) : condition(c), body(b) {}
    
    // ПОВЕРНУЛИ ПОВНИЙ JSON
    string toJSON() const override {
        return "{\"type\": \"While\", \"condition\": " + condition->toJSON() + ", \"body\": " + body->toJSON() + "}";
    }

    void codegen() override {
        string labelStart = newLabel();
        string labelEnd = newLabel();
        emit("LABEL", labelStart);
        condition->codegen();
        emit("JZ", labelEnd);
        body->codegen();
        emit("JMP", labelStart);
        emit("LABEL", labelEnd);
    }
};

class PrintStatement : public Statement {
    Expression* expr;
public:
    PrintStatement(Expression* e) : expr(e) {}
    
    string toJSON() const override {
        return "{\"type\": \"Print\", \"expression\": " + expr->toJSON() + "}";
    }

    void codegen() override {
        expr->codegen();
        emit("PRINT");
    }
};

class ScanStatement : public Statement {
    string name;
public:
    ScanStatement(const char* n) : name(n) {}
    
    string toJSON() const override {
        return "{\"type\": \"Scan\", \"variable\": \"" + name + "\"}";
    }

    void codegen() override {
        emit("SCAN", name);
    }
};

#endif