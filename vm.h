#ifndef VM_H
#define VM_H

#include <iostream>
#include <vector>
#include <string>
#include <map>
#include <stack>
#include <sstream>

using namespace std;

class VirtualMachine {
    map<string, float> memory; // Пам'ять змінних (RAM)
    stack<float> stack;        // Стек обчислень
    
    // Знайти індекс мітки (для стрибків)
    int findLabel(const vector<string>& prog, const string& label) {
        for (int i = 0; i < prog.size(); ++i) {
            if (prog[i] == "LABEL " + label) return i;
        }
        return -1;
    }

public:
    void run(const vector<string>& prog) {
        cout << "\n--- Running VM ---\n";
        
        for (int ip = 0; ip < prog.size(); ++ip) { // ip = Instruction Pointer
            string line = prog[ip];
            stringstream ss(line);
            string opcode, arg;
            ss >> opcode >> arg;

            if (opcode == "PUSH") {
                stack.push(stof(arg));
            } 
            else if (opcode == "LOAD") {
                stack.push(memory[arg]);
            } 
            else if (opcode == "STORE") {
                float val = stack.top(); stack.pop();
                memory[arg] = val;
            } 
            else if (opcode == "ADD") {
                float b = stack.top(); stack.pop();
                float a = stack.top(); stack.pop();
                stack.push(a + b);
            }
            else if (opcode == "SUB") {
                float b = stack.top(); stack.pop();
                float a = stack.top(); stack.pop();
                stack.push(a - b);
            }
            else if (opcode == "MUL") {
                float b = stack.top(); stack.pop();
                float a = stack.top(); stack.pop();
                stack.push(a * b);
            }
            else if (opcode == "DIV") {
                float b = stack.top(); stack.pop();
                float a = stack.top(); stack.pop();
                stack.push(a / b); // Тут можна додати перевірку на 0
            }
            else if (opcode == "GT") {
                float b = stack.top(); stack.pop();
                float a = stack.top(); stack.pop();
                stack.push(a > b ? 1.0 : 0.0);
            }
            else if (opcode == "LT") {
                float b = stack.top(); stack.pop();
                float a = stack.top(); stack.pop();
                stack.push(a < b ? 1.0 : 0.0);
            }
            else if (opcode == "EQ") {
                float b = stack.top(); stack.pop();
                float a = stack.top(); stack.pop();
                stack.push(a == b ? 1.0 : 0.0);
            }
            else if (opcode == "PRINT") {
                float val = stack.top(); stack.pop();
                cout << "OUTPUT: " << val << endl;
            }
            else if (opcode == "SCAN") {
                float val;
                cout << "INPUT (" << arg << "): ";
                cin >> val;
                memory[arg] = val;
            }
            else if (opcode == "JMP") {
                ip = findLabel(prog, arg);
            }
            else if (opcode == "JZ") { // Jump if Zero
                float val = stack.top(); stack.pop();
                if (val == 0.0) {
                    ip = findLabel(prog, arg);
                }
            }
            else if (opcode == "LABEL") {
                // Нічого не робимо, це просто мітка
            }
        }
        cout << "--- Execution Finished ---\n";
    }
};

#endif