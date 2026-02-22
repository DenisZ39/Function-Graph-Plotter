// 1. SETARI WINDOWS
#define NOMINMAX
#undef max
#undef min
#include <windows.h>

#include <iostream>
#include <vector>
#include <stack>
#include <string>
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <cfloat>
#include <ctime>

// grafica
#include <graphics.h>
#include <winbgim.h>
#include <conio.h>

using namespace std;


// 1. CONFIGURARI


int WIN_W = 1600;
int WIN_H = 900;
const int MENU_W = 280;

const double MAX_ZOOM = 1.0e10;
const double MIN_ZOOM = 1.0e-3;
const int SAMPLES_PER_PIXEL = 10;

#ifndef COLOR
#define COLOR(r,g,b) RGB(r,g,b)
#endif

// culori
const int PALETTE[] = {
    COLOR(220, 20, 60),   // rosu
    COLOR(0, 100, 200),   // albastru
    COLOR(0, 150, 0),     // verde
    COLOR(255, 140, 0),   // portocaliu
    COLOR(148, 0, 211),   // violet
    COLOR(0, 244, 252)    // cyan
};

struct Token {
    int type;
    double val;
    string text;
    int priority;
};
struct FunctionEntry {
     string text;
     vector<Token> rpn;
      int color;
};

vector<FunctionEntry> FUNCTIONS;
int SELECTED_FUNC_INDEX = -1;

string CURRENT_INPUT = "";
bool IS_TYPING = false;
bool SHOW_ANALYSIS = false;
char MSG_STATUS[100] = "Astept comenzi";

double ZOOM = 40.0;
double CameraX = 0.0;
double CameraY = 0.0;

// Logica Input
int INPUT_MODE = 0;
double DOMAIN_MIN = -1e9;
double DOMAIN_MAX = 1e9;

// Integrala & Calcul
bool SHOW_INTEGRAL_AREA = false;
double INT_A = 0, INT_B = 0;
bool SHOW_POINT_RESULT = false;
double CALC_X_VAL = 0;
double CALC_Y_RES = 0;

const double VAL_ERR = 2e9;


// 2. utilitare


void fixConsole() {
    HANDLE hInput = GetStdHandle(STD_INPUT_HANDLE);
    DWORD prev_mode;
    GetConsoleMode(hInput, &prev_mode);
    SetConsoleMode(hInput, prev_mode & ~ENABLE_QUICK_EDIT_MODE);
    ShowWindow(GetConsoleWindow(), SW_MINIMIZE);
}

void setupWindow() {
    int scrW = GetSystemMetrics(SM_CXSCREEN);
    int scrH = GetSystemMetrics(SM_CYSCREEN);
    if (WIN_W > scrW) WIN_W = scrW - 50;
    if (WIN_H > scrH) WIN_H = scrH - 80;
}

double myMax(double a, double b) { return (a > b) ? a : b; }
double myMin(double a, double b) { return (a < b) ? a : b; }
int myMaxInt(int a, int b) { return (a > b) ? a : b; }
int myMinInt(int a, int b) { return (a < b) ? a : b; }


// 3. calcul matematic


bool isValid(double x) { return fabs(x) < VAL_ERR / 2.0; }

double _sin(double x) {
    return isValid(x) ? sin(x) : VAL_ERR;
}
double _cos(double x) {
    return isValid(x) ? cos(x) : VAL_ERR;
}
double _ln(double x) {
    return (isValid(x) && x > 0.00001) ? log(x) : VAL_ERR;
}
double _sqrt(double x) {
    return (isValid(x) && x >= 0) ? sqrt(x) : VAL_ERR;
}
double _abs(double x) {
    return isValid(x) ? fabs(x) : VAL_ERR;
}
double _exp(double x) {
    return (isValid(x) && x < 60) ? exp(x) : VAL_ERR;
}
double _tan(double x) {
    return isValid(x) ? tan(x) : VAL_ERR;
}
double _ctg(double x) {
    return (isValid(x) && fabs(tan(x)) > 1e-9) ? 1.0/tan(x) : VAL_ERR;
}

int getPriority(string op) {
    if(op == "(") return 0;
    if(op == "+" || op == "-") return 1;
    if(op == "*" || op == "/") return 2;
    if(op == "^") return 3;
    return 4;
}
bool isOpChar(char c) {
    return strchr("()+-*/^", c) != NULL;
}

vector<Token> compileToRPN(string expr) {
    vector<Token> outputQ;
    stack<Token> opStack;
    for (size_t i = 0; i < expr.length(); ++i) {
        if (isspace(expr[i])) continue;
        if (isdigit(expr[i]) || expr[i] == '.') {
            string numStr;
            while(i < expr.length() && (isdigit(expr[i]) || expr[i] == '.')) numStr += expr[i++];
            i--;
            Token t; t.type=0; t.val=atof(numStr.c_str()); outputQ.push_back(t);
        }
        else if (expr[i] == 'x') {
            Token t; t.type=3; t.text="x"; outputQ.push_back(t);
        }
        else if (expr[i] == '-') {
            bool unary = (i == 0 || (i > 0 && expr[i-1] == '('));
            if(unary) {
                    Token t; t.type=0; t.val=0; outputQ.push_back(t);
            }
            Token t; t.type=1; t.text="-"; t.priority=1;
            while(!opStack.empty() && opStack.top().type != 2 && opStack.top().priority >= t.priority) {
                outputQ.push_back(opStack.top()); opStack.pop();
            }
            opStack.push(t);
        }
        else if (isalpha(expr[i])) {
            string word;
            while(i < expr.length() && isalpha(expr[i])) word += expr[i++];
            i--;
            Token t; t.type=2; t.text=word; t.priority=5; opStack.push(t);
        }
        else if (isOpChar(expr[i])) {
            string opStr(1, expr[i]);
            if (opStr == "(") {
                Token t; t.type=1; t.text="("; t.priority=0; opStack.push(t);
            }
            else if (opStr == ")") {
                while(!opStack.empty() && opStack.top().text != "(") {
                    outputQ.push_back(opStack.top()); opStack.pop();
                }
                if(!opStack.empty()) opStack.pop();
                if(!opStack.empty() && opStack.top().type == 2) { outputQ.push_back(opStack.top()); opStack.pop(); }
            }
            else {
                Token t; t.type=1; t.text=opStr; t.priority=getPriority(opStr);
                while(!opStack.empty() && opStack.top().text != "(" && opStack.top().priority >= t.priority) {
                    outputQ.push_back(opStack.top()); opStack.pop();
                }
                opStack.push(t);
            }
        }
    }
    while(!opStack.empty()) {
            outputQ.push_back(opStack.top()); opStack.pop();
    }
    return outputQ;
}

double evalRPN(const vector<Token>& rpn, double x) {
    static double st[256]; int top = -1;
    for(size_t i=0; i<rpn.size(); ++i) {
        Token t = rpn[i];
        if(t.type == 0) st[++top] = t.val;
        else if(t.type == 3) st[++top] = x;
        else if(t.type == 1) {
            if(top < 1) return VAL_ERR;
            double v2 = st[top--], v1 = st[top--];
            if(!isValid(v1) || !isValid(v2)) {
                    st[++top] = VAL_ERR; continue;
            }
            if(t.text == "+") st[++top] = v1 + v2;
            else if(t.text == "-") st[++top] = v1 - v2;
            else if(t.text == "*") st[++top] = v1 * v2;
            else if(t.text == "/") st[++top] = (fabs(v2)>1e-9 ? v1/v2 : VAL_ERR);
            else if(t.text == "^") st[++top] = (v1 < 0 && floor(v2)!=v2) ? VAL_ERR : pow(v1, v2);
        }
        else if(t.type == 2) {
            if(top < 0) return VAL_ERR;
            double v = st[top--];
            if(t.text == "sin") st[++top] = _sin(v);
            else if(t.text == "cos") st[++top] = _cos(v);
            else if(t.text == "abs") st[++top] = _abs(v);
            else if(t.text == "sqrt") st[++top] = _sqrt(v);
            else if(t.text == "ln") st[++top] = _ln(v);
            else if(t.text == "exp") st[++top] = _exp(v);
            else if(t.text == "tg" || t.text == "tan") st[++top] = _tan(v);
            else if(t.text == "ctg") st[++top] = _ctg(v);
            else st[++top] = VAL_ERR;
        }
    }
    return (top == 0) ? st[0] : VAL_ERR;
}

// 4. grafica

int toScrX(double mathX) {
    return MENU_W + (WIN_W-MENU_W)/2 + (int)((mathX - CameraX)*ZOOM);
}
int toScrY(double mathY) {
     return WIN_H/2 - (int)((mathY - CameraY)*ZOOM);
}
double toMathX(int scrX) {
    return CameraX + (double)(scrX - MENU_W - (WIN_W-MENU_W)/2)/ZOOM;
}
double toMathY(int scrY) {
    return CameraY + (double)(WIN_H/2 - scrY)/ZOOM;
}

void formatNum(char* b, double n) {
    if(fabs(n) < 1e-9) sprintf(b, "0");
    else if(fabs(n - round(n)) < 1e-9) sprintf(b, "%.0f", n);
    else sprintf(b, "%.2g", n);
}

void drawGrid() {
    setfillstyle(SOLID_FILL, COLOR(255,255,255));
    bar(MENU_W, 0, WIN_W, WIN_H);

    double rawStep = 100.0 / ZOOM;
    double step = pow(10, floor(log10(rawStep)));
    if(step * 2 >= rawStep) step *= 2;
    else if(step * 5 >= rawStep) step *= 5;
    else step *= 10;
    if(step < 1.0e-9) step = 1.0e-9;

    double left = toMathX(MENU_W), right = toMathX(WIN_W);
    double top = toMathY(0), bottom = toMathY(WIN_H);

    setbkcolor(COLOR(255,255,255));
    setcolor(COLOR(225,255,225));
    setlinestyle(SOLID_LINE, 0, 1);

    settextstyle(SANS_SERIF_FONT, HORIZ_DIR, 1);
    setusercharsize(1, 2, 1, 2);

    settextjustify(CENTER_TEXT, TOP_TEXT);
    int safe = 0;
    for(double x = floor(left/step)*step; x <= right; x += step) {
        if(++safe > 2000) break;
        int px = toScrX(x);
        line(px, 0, px, WIN_H);
        if(fabs(x) > 1e-9) {
            char buf[32];
            formatNum(buf, x);
            setcolor(COLOR(100,100,100));
            int py = toScrY(0);
            if(py < 5) py=5;
            if(py > WIN_H-15) py=WIN_H-15;
            outtextxy(px, py+2, buf);
            setcolor(COLOR(225,225,225));
        }
        if(x + step == x) break;
    }
    settextjustify(RIGHT_TEXT, CENTER_TEXT);
    safe = 0;
    for(double y = floor(bottom/step)*step; y <= top; y += step) {
        if(++safe > 2000) break;
        int py = toScrY(y);
        line(MENU_W, py, WIN_W, py);
        if(fabs(y) > 1e-9) {
            char buf[32];
            formatNum(buf, y);
            setcolor(COLOR(100,100,100));

            int px = toScrX(0);
            if(px < MENU_W+5) px=MENU_W+5;
            if(px > WIN_W-5) px=WIN_W-5;

            outtextxy(px-2, py, buf);
            setcolor(COLOR(225,225,225));
        }
        if(y + step == y) break;
    }
    setcolor(COLOR(0,0,0));
    setlinestyle(SOLID_LINE, 0, 3);

    int zx = toScrX(0), zy = toScrY(0);
    if(zx >= MENU_W)
        line(zx, 0, zx, WIN_H);
    if(zy >= 0 && zy <= WIN_H)
        line(MENU_W, zy, WIN_W, zy);
}

void drawFunctions(bool moving) {
    setviewport(MENU_W, 0, WIN_W, WIN_H, 1);

    int currentSamples = moving ? 5 : SAMPLES_PER_PIXEL;

    for(size_t i=0; i<FUNCTIONS.size(); i++) {
        setcolor(FUNCTIONS[i].color);
        setlinestyle(SOLID_LINE, 0, 2);

        for(int px=0; px < WIN_W-MENU_W; px++) {
            double mx = toMathX(MENU_W + px);
            if(mx < DOMAIN_MIN || mx > DOMAIN_MAX) continue;

            double next_mx = toMathX(MENU_W + px + 1);
            double step = (next_mx - mx) / currentSamples;

            double minY = 1e9, maxY = -1e9;
            bool valid = false;

            for(int k=0; k<=currentSamples; k++) {
                double checkX = mx + k*step;
                double val = evalRPN(FUNCTIONS[i].rpn, checkX);
                if(isValid(val)) {
                    if(val < minY) minY = val;
                    if(val > maxY) maxY = val;
                    valid = true;
                }
            }

            if(valid) {
                int py1 = toScrY(maxY);
                int py2 = toScrY(minY);
                if (abs(py1 - py2) < WIN_H) { // Fix Asimptota
                    if(py2 > -5000 && py1 < WIN_H + 2000) {
                        if (py1 == py2) putpixel(px, py1, FUNCTIONS[i].color);
                        else line(px, py1, px, py2);
                    }
                }
            }
        }

        // Punct Calculat
        if(SHOW_POINT_RESULT && (int)i == SELECTED_FUNC_INDEX) {
            int px = toScrX(CALC_X_VAL) - MENU_W;
            int py = toScrY(CALC_Y_RES);
            if(px > 0 && px < WIN_W-MENU_W && py > 0 && py < WIN_H) {
                setcolor(BLACK);
                setlinestyle(SOLID_LINE, 0, 2);
                circle(px, py, 6);
                setfillstyle(SOLID_FILL, RED);
                fillellipse(px, py, 5, 5);
            }
        }

        // analiza&pct min/max
        if(SHOW_ANALYSIS && !moving) {
            setcolor(0);
            double pY = evalRPN(FUNCTIONS[i].rpn, toMathX(MENU_W));
            double pSlope = 0;
            for(int px=0; px < WIN_W-MENU_W; px+=5) {
                double cx = toMathX(MENU_W + px);
                if(cx < DOMAIN_MIN || cx > DOMAIN_MAX) continue;

                double cy = evalRPN(FUNCTIONS[i].rpn, cx);
                if(isValid(cy) && isValid(pY)) {
                    double slope = cy - pY;
                    if((pSlope > 0 && slope < 0) || (pSlope < 0 && slope > 0)) {
                        int py = toScrY(pY);
                        if(py>0 && py<WIN_H) {
                            setfillstyle(SOLID_FILL, (pSlope>0)?COLOR(255,215,0):COLOR(0,255,255));
                            fillellipse(px-5, py, 4, 4);
                        }
                    }
                    pSlope = slope;
                }
                pY = cy;
            }
        }
    }
    setviewport(0,0,WIN_W,WIN_H,1);
}

double calcIntegral(const FunctionEntry& f, double a, double b) {
    if(a > b) { double t=a; a=b; b=t; }
    double sum = 0, dx = (b-a)/2000.0;
    for(int i=0; i<2000; i++) {
        double y = evalRPN(f.rpn, a + (i+0.5)*dx);
        if(isValid(y)) sum += y*dx;
    }
    return sum;
}

void saveFunc() {
    ofstream f("data.txt");
    for(size_t i=0; i<FUNCTIONS.size(); i++) f << FUNCTIONS[i].text << endl;
    f.close(); strcpy(MSG_STATUS, "Salvat");
}
void loadFunc() {
    ifstream f("data.txt");
    if(!f) {
        strcpy(MSG_STATUS, "Fisier lipsa");
        return;
    }
    FUNCTIONS.clear(); string s;
    int count = 0;
    while(getline(f, s)) {
        if(s.empty()) continue;
        if(count >= 6) break;
        FunctionEntry fe; fe.text = s; fe.rpn = compileToRPN(s);
        fe.color = PALETTE[FUNCTIONS.size()%6];
        FUNCTIONS.push_back(fe);
        count++;
    }
    SELECTED_FUNC_INDEX = (FUNCTIONS.empty() ? -1 : 0);
    f.close();
    strcpy(MSG_STATUS, "Incarcat");
}

// UI & MAIN

bool btn(int x, int y, int w, int h, char* txt, int mx, int my) {
    bool hover = (mx>=x && mx<=x+w && my>=y && my<=y+h);
    setfillstyle(SOLID_FILL, hover ? COLOR(220,240,255) : COLOR(255,255,255));
    bar(x,y,x+w,y+h);
    setcolor(COLOR(150,150,150));
    rectangle(x,y,x+w,y+h);
    setbkcolor(hover ? COLOR(220,240,255) : COLOR(255,255,255));
    setcolor(COLOR(0,0,0));
    settextjustify(CENTER_TEXT, CENTER_TEXT);
    outtextxy(x+w/2, y+h/2+4, txt);

    return hover;
}

bool btnX(int x, int y, int size, int mx, int my) {
    bool hover = (mx>=x && mx<=x+size && my>=y && my<=y+size);
    setcolor(COLOR(200,0,0));
    setlinestyle(SOLID_LINE,0,2);
    line(x,y,x+size,y+size);
    line(x,y+size,x+size,y);

    if(hover)
        rectangle(x-2,y-2,x+size+2,y+size+2);
    return hover;
}

void drawUI(int mx, int my) {
    setfillstyle(SOLID_FILL, COLOR(240,240,240));
    bar(0,0,MENU_W,WIN_H);
    setcolor(COLOR(180,180,180));
    line(MENU_W,0,MENU_W,WIN_H);
    setbkcolor(COLOR(240,240,240));
    setcolor(COLOR(0,0,0));
    settextstyle(BOLD_FONT, HORIZ_DIR, 3);
    settextjustify(LEFT_TEXT, TOP_TEXT);
    outtextxy(20, 20, "Grafic functii");

    int y = 80;
    settextstyle(SANS_SERIF_FONT, HORIZ_DIR, 1);
    for(size_t i=0; i<FUNCTIONS.size(); i++) {
        if(i == SELECTED_FUNC_INDEX) {
            setfillstyle(SOLID_FILL, COLOR(220, 220, 220));
            bar(10, y, MENU_W-10, y+30);
        }

        setfillstyle(SOLID_FILL, FUNCTIONS[i].color);
        fillellipse(30, y+15, 6, 6);
        setbkcolor(i == SELECTED_FUNC_INDEX ? COLOR(220,220,220) : COLOR(240,240,240));
        setcolor(COLOR(0,0,0));
        settextjustify(LEFT_TEXT, CENTER_TEXT);
        string t = FUNCTIONS[i].text;
        if(t.size()>18) t=t.substr(0,16)+"..";
        outtextxy(45, y+20, (char*)t.c_str());
        btnX(MENU_W-30, y+10, 10, mx, my);
        y += 35;
    }

    y = myMaxInt(y, 250);
    setcolor(COLOR(0,0,0));
    settextjustify(LEFT_TEXT, TOP_TEXT);

    if(INPUT_MODE == 0) outtextxy(20, y, "Adauga functie:");
    else if(INPUT_MODE == 1) outtextxy(20, y, "Set Min X:");
    else if(INPUT_MODE == 2) outtextxy(20, y, "Set Max X:");
    else if(INPUT_MODE == 5) outtextxy(20, y, "Int Start (a):");
    else if(INPUT_MODE == 6) outtextxy(20, y, "Int Final (b):");
    else if(INPUT_MODE == 7) outtextxy(20, y, "Calculeaza pt x=");

    y += 25;
    setfillstyle(SOLID_FILL, COLOR(255,255,255));
    bar(20, y, MENU_W-20, y+30);
    setcolor(IS_TYPING ? COLOR(255,0,0) : COLOR(0,0,0));
    rectangle(20, y, MENU_W-20, y+30);
    setbkcolor(WHITE);
    setcolor(BLACK);
    settextjustify(LEFT_TEXT, CENTER_TEXT);
    string show = CURRENT_INPUT + (IS_TYPING ? "|" : "");
    if(show.size()>22) show="..."+show.substr(show.size()-20);
    outtextxy(25, y+20, (char*)show.c_str());

    y += 40;
    setbkcolor(COLOR(240,240,240));
    setcolor(COLOR(0,0,200));
    settextjustify(LEFT_TEXT, TOP_TEXT);
    outtextxy(20, y, MSG_STATUS);

    int by = WIN_H - 260;
    btn(20, by, 110, 30, "Analiza", mx, my);
    btn(140, by, 110, 30, "Integrala", mx, my);
    by += 40;

    btn(20, by, 110, 30, "Calcul f(x)", mx, my);
    btn(140, by, 110, 30, "Sterge", mx, my);
    by += 40;

    btn(20, by, 110, 30, "Set Range", mx, my);
    btn(140, by, 110, 30, "Reset", mx, my);
    by += 40;

    btn(20, by, 110, 30, "Save", mx, my);
    btn(140, by, 110, 30, "Load", mx, my);
    by += 40;

    btn(75, by, 110, 30, "Exit", mx, my);
}

int main() {
    fixConsole();
    setupWindow();
    initwindow(WIN_W, WIN_H, "Grafic functii", 0, 0);

    int page = 0;
    bool moving = false;

    while(1) {
        setactivepage(page);
        cleardevice();

        int mx = mousex(), my = mousey();
        bool click = ismouseclick(WM_LBUTTONDOWN);
        if(click) clearmouseclick(WM_LBUTTONDOWN);

        int inputY = myMaxInt(80 + (int)FUNCTIONS.size()*35, 250) + 25;
        int btnY = WIN_H - 260;

        if(click) {
            bool clickOnX = false;
            int fy = 80;
            for(size_t i=0; i<FUNCTIONS.size(); i++) {
                if(mx >= MENU_W-35 && mx <= MENU_W-15 && my >= fy+10 && my <= fy+30) {
                    FUNCTIONS.erase(FUNCTIONS.begin() + i);
                    if(SELECTED_FUNC_INDEX == i)
                        SELECTED_FUNC_INDEX = -1;
                    else if(SELECTED_FUNC_INDEX > i)
                        SELECTED_FUNC_INDEX--;
                    clickOnX=true;
                    break;
                }
                if(mx > 10 && mx < MENU_W-40 && my >= fy && my <= fy+30) {
                    SELECTED_FUNC_INDEX = i;
                    clickOnX = true;
                }
                fy += 35;
            }

            if(!clickOnX) {
                if(mx>20 && mx<MENU_W-20 && my>inputY && my<inputY+30) IS_TYPING = true;
                else if(mx < MENU_W) {
                    IS_TYPING = false;

                    // rand 1
                    if(mx>20 && mx<130 && my>btnY && my<btnY+30)
                        SHOW_ANALYSIS = !SHOW_ANALYSIS;
                    if(mx>140 && mx<250 && my>btnY && my<btnY+30) { // integrala
                        if(SELECTED_FUNC_INDEX != -1 && !FUNCTIONS.empty()) {
                            INPUT_MODE = 5;
                            CURRENT_INPUT = "";
                            IS_TYPING = true;
                            strcpy(MSG_STATUS, "Limita Stanga (a):");
                        }
                        else strcpy(MSG_STATUS, "Selecteaza functie");
                    }

                    // rand 2
                    if(mx>20 && mx<130 && my>btnY+40 && my<btnY+70) { // calcul f(X)
                        if(SELECTED_FUNC_INDEX != -1 && !FUNCTIONS.empty()) {
                            INPUT_MODE = 7;
                            CURRENT_INPUT = "";
                            IS_TYPING = true;
                            strcpy(MSG_STATUS, "Scrie x");
                        } else strcpy(MSG_STATUS, "Selecteazã functie");
                    }
                    if(mx>140 && mx<250 && my>btnY+40 && my<btnY+70) {
                            FUNCTIONS.clear();
                            SELECTED_FUNC_INDEX=-1;
                    }

                    // rand 3
                    if(mx>20 && mx<130 && my>btnY+80 && my<btnY+110) {
                        INPUT_MODE = 1;
                        CURRENT_INPUT = "";
                        IS_TYPING = true;
                        strcpy(MSG_STATUS, "Min X");
                    }
                    if(mx>140 && mx<250 && my>btnY+80 && my<btnY+110) {
                        ZOOM=40;
                        CameraX=0;
                        CameraY=0;
                        DOMAIN_MIN = -1e9;
                        DOMAIN_MAX = 1e9;
                        SHOW_INTEGRAL_AREA=false;
                         SHOW_POINT_RESULT=false;
                    }

                    // rand 4
                    if(mx>20 && mx<130 && my>btnY+120 && my<btnY+150) saveFunc();
                    if(mx>140 && mx<250 && my>btnY+120 && my<btnY+150) loadFunc();

                    // rand 5
                    if(mx>75 && mx<185 && my>btnY+160 && my<btnY+190) return 0;

                }
                else {
                    IS_TYPING = false;
                }
            }
        }

        if(kbhit()) {
            char k = getch();
            if(IS_TYPING) {
                if(k==8 && !CURRENT_INPUT.empty()) CURRENT_INPUT.pop_back();
                else if(k==13 && !CURRENT_INPUT.empty()) {
                    if(INPUT_MODE == 0) {
                        if(FUNCTIONS.size() < 6) {
                            FunctionEntry fe;
                            fe.text = CURRENT_INPUT;
                            fe.rpn = compileToRPN(CURRENT_INPUT);
                            fe.color = PALETTE[FUNCTIONS.size()%6];
                            FUNCTIONS.push_back(fe);
                            SELECTED_FUNC_INDEX = FUNCTIONS.size()-1;
                            CURRENT_INPUT = "";
                        }
                    }
                    else if(INPUT_MODE == 1) {
                            DOMAIN_MIN = atof(CURRENT_INPUT.c_str());
                            INPUT_MODE=2; CURRENT_INPUT="";
                            strcpy(MSG_STATUS, "Max X");
                    }
                    else if(INPUT_MODE == 2) {
                            DOMAIN_MAX = atof(CURRENT_INPUT.c_str());
                            INPUT_MODE=0;
                            CURRENT_INPUT="";
                            strcpy(MSG_STATUS, "Domeniu Setat!");
                            IS_TYPING=false;
                    }

                    else if(INPUT_MODE == 5) {
                            INT_A = atof(CURRENT_INPUT.c_str());
                            INPUT_MODE = 6; CURRENT_INPUT = "";
                            strcpy(MSG_STATUS, "Limita Dreapta (b):");
                    }
                    else if(INPUT_MODE == 6) { // integrala
                        INT_B = atof(CURRENT_INPUT.c_str());
                        INPUT_MODE = 0;
                        CURRENT_INPUT = "";
                        IS_TYPING = false;

                        SHOW_INTEGRAL_AREA = true;
                        SHOW_POINT_RESULT = false;
                    }
                    else if(INPUT_MODE == 7) { // calcul f(X)
                        CALC_X_VAL = atof(CURRENT_INPUT.c_str());

                        SHOW_POINT_RESULT = true;
                        SHOW_INTEGRAL_AREA = false;

                        INPUT_MODE = 0;
                        CURRENT_INPUT = "";
                        IS_TYPING = false;
                    }
                }
                else if(k>=32 && k<=126) CURRENT_INPUT += k;
            }
            else {
                double s = 20.0/ZOOM;
                if(GetAsyncKeyState('W') & 0x8000) {
                    CameraY+=s;
                    moving=true;
                }
                else if(GetAsyncKeyState('S') & 0x8000) {
                        CameraY-=s;
                        moving=true;
                }
                else if(GetAsyncKeyState('A') & 0x8000) {
                        CameraX-=s;
                        moving=true;
                }
                else if(GetAsyncKeyState('D') & 0x8000) {
                        CameraX+=s;
                        moving=true;
                }
                else if(GetAsyncKeyState(VK_ADD) & 0x8000 || GetAsyncKeyState(0xBB) & 0x8000) {
                        if(ZOOM*1.1 < MAX_ZOOM) ZOOM*=1.1;
                        moving=true;
                }
                else if(GetAsyncKeyState(VK_SUBTRACT) & 0x8000 || GetAsyncKeyState(0xBD) & 0x8000) {
                        if(ZOOM/1.1 > MIN_ZOOM) ZOOM/=1.1;
                        moving=true;
                }
                else if(GetAsyncKeyState(VK_ESCAPE) & 0x8000) return 0;
                else moving = false;
                while(kbhit()) getch();
            }
        } else moving=false;

        if (SELECTED_FUNC_INDEX != -1 && SELECTED_FUNC_INDEX < FUNCTIONS.size()) {

            // actualizeaza calculul pt f(x)
            if (SHOW_POINT_RESULT) {
                CALC_Y_RES = evalRPN(FUNCTIONS[SELECTED_FUNC_INDEX].rpn, CALC_X_VAL);
                sprintf(MSG_STATUS, "f(%.2f) = %.4f", CALC_X_VAL, CALC_Y_RES);
            }

            // actualizeaza calcul pt integrala
            if (SHOW_INTEGRAL_AREA) {
                double val = calcIntegral(FUNCTIONS[SELECTED_FUNC_INDEX], INT_A, INT_B);
                sprintf(MSG_STATUS, "Aria: %.4f", val);
            }
        }

        drawGrid();

        // hasura integrala
        if(SHOW_INTEGRAL_AREA && SELECTED_FUNC_INDEX != -1) {
            setcolor(FUNCTIONS[SELECTED_FUNC_INDEX].color);
            setlinestyle(SOLID_LINE, 0, 1);
            int x1 = toScrX(INT_A), x2 = toScrX(INT_B);

            // calculam axa Y
            int zeroY = toScrY(0);

            // linii rare hasura
            double step = 5.0 / ZOOM;
            double startX = ceil(INT_A/step)*step;

            for(double x = startX; x <= INT_B; x += step) {
                if(x < INT_A) continue;
                double yVal = evalRPN(FUNCTIONS[SELECTED_FUNC_INDEX].rpn, x);
                if(isValid(yVal)) {
                    int px = toScrX(x);
                    int py = toScrY(yVal);
                    // desenam linie de la axa X (0) pana la functie
                    line(px, zeroY, px, py);
                }
            }

            // linii delimitatoare groase
            setlinestyle(SOLID_LINE, 0, 3);
            line(x1, 0, x1, WIN_H);
            line(x2, 0, x2, WIN_H);
        }

        drawFunctions(moving);

        if(SHOW_ANALYSIS && mx > MENU_W) {
             double mX = toMathX(mx);
             double mY = toMathY(my);
             char txt[64];
             sprintf(txt, "(%.2f, %.2f)", mX, mY);
             setbkcolor(COLOR(255,255,220));
             setcolor(BLACK);
             settextjustify(LEFT_TEXT, BOTTOM_TEXT);
             outtextxy(mx+10, my-10, txt);
        }

        drawUI(mx, my);

        setvisualpage(page);
        page = 1 - page;
        delay(50);
    }
    return 0;
}
