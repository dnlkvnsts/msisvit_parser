#include <windows.h>
#include <commdlg.h>
#include <string>
#include <fstream> 
#include <vector>
#include <map>
#include <set>
#include <regex>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <algorithm>

using namespace std;

// Функция для перевода UTF-8 (который в коде) в WideChar (который понимает Windows)
wstring Utf8ToWide(const string& str) {
    if (str.empty()) return L"";
    int size_needed = MultiByteToWideChar(CP_UTF8, 0, &str[0], (int)str.size(), NULL, 0);
    wstring wstrTo(size_needed, 0);
    MultiByteToWideChar(CP_UTF8, 0, &str[0], (int)str.size(), &wstrTo[0], size_needed);
    return wstrTo;
}

// Считает реальное кол-во символов (чтобы русские буквы не ломали таблицу)
int visible_len(const string& str) {
    int len = 0;
    for (int i = 0; i < str.length(); i++) {
        if ((str[i] & 0xc0) != 0x80) len++;
    }
    return len;
}

// Добавляет пробелы для выравнивания
string pad_right(string s, int width) {
    int cur = visible_len(s);
    if (cur >= width) return s;
    return s + string(width - cur, ' ');
}

// Очистка и обрезка текста в ячейке
string fmt_cell(string s, int width) {
    replace(s.begin(), s.end(), '\n', ' ');
    replace(s.begin(), s.end(), '\r', ' ');
    if (visible_len(s) > width) {
        string res = "";
        int cnt = 0;
        for (int i = 0; i < s.length() && cnt < width - 3; i++) {
            res += s[i];
            if ((s[i] & 0xc0) != 0x80) cnt++;
        }
        return res + "...";
    }
    return pad_right(s, width);
}

struct Halstead {
    map<string, int> operators, operands;
    int n1 = 0, n2 = 0, N1 = 0, N2 = 0;
};

set<string> ruby_ops = {"+", "-", "*", "/", "%", "**", "=", "+=", "-=", "*=", "==", "!=", ">", "<", ">=", "<=", "&&", "||", "!", "and", "or", "not", "&", "|", "^", "<<", ">>", ".", "..", ";", "def", "if", "unless", "while", "until", "for", "case", "return", "puts", "print", "gets", "to_i", "Math.sqrt", "round", "abs", "()", "[]", ",", "each", "\"\""};
set<string> ignore_keywords = {"end", "else", "elsif", "do", "then", "in", "when"};

void analyze(string code, Halstead& m) {
    m.operators.clear(); m.operands.clear(); m.N1 = 0; m.N2 = 0;
    code = regex_replace(code, regex("#.*"), "");
    smatch match;
    regex str_re(R"("(?:[^"\\]|\\.)*"|'(?:[^'\\]|\\.)*')");
    string rem = code;
    while (regex_search(rem, match, str_re)) {
        m.operators["\"\""]++; m.N1++;
        m.operands[match.str()]++; m.N2++;
        rem = match.prefix().str() + " _S_ " + match.suffix().str();
    }
    regex tok_re(R"(\w+\.\w+|==|!=|>=|<=|\*\*|<<|>>|\+=|-=|\*=|&&|\|\||\.\.|;|[\w?]+|[-+*/%=<>!&|^~().,\[\]])");
    auto words_begin = sregex_iterator(rem.begin(), rem.end(), tok_re);
    auto words_end = sregex_iterator();
    for (sregex_iterator i = words_begin; i != words_end; ++i) {
        string t = i->str();
        if (t == "_S_") continue;
        if (t == "(" || t == ")") { if (t == "(") { m.operators["()"]++; m.N1++; } continue; }
        if (t == "[" || t == "]") { if (t == "[") { m.operators["[]"]++; m.N1++; } continue; }
        if (ruby_ops.count(t)) { m.operators[t]++; m.N1++; }
        else if (ignore_keywords.count(t)) continue;
        else if (regex_match(t, regex(R"(\d+\.?\d*|true|false)"))) { m.operands[t]++; m.N2++; }
        else if (regex_match(t, regex(R"([a-zA-Z_]\w*[!?]?)"))) {
            auto next = i; ++next;
            if (next != words_end && next->str() == "(") { m.operators[t]++; m.N1++; }
            else { m.operands[t]++; m.N2++; }
        }
    }
    m.n1 = m.operators.size(); m.n2 = m.operands.size();
}

HWND hEdit, hStaticResult;
HFONT hFont;

void RunAnalysis(HWND hwnd) {
    char szFile[260] = {0};
    OPENFILENAMEA ofn = {0};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd;
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = sizeof(szFile);
    ofn.lpstrFilter = "Ruby Files\0*.rb\0All Files\0*.*\0";
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;

    if (GetOpenFileNameA(&ofn)) {
        ifstream file(szFile);
        string content((istreambuf_iterator<char>(file)), istreambuf_iterator<char>());
        Halstead m; analyze(content, m);

        stringstream ss;
        vector<pair<string, int>> ops_v(m.operators.begin(), m.operators.end());
        vector<pair<string, int>> opd_v(m.operands.begin(), m.operands.end());
        size_t rows = max(ops_v.size(), opd_v.size());

        string line = "+-----+----------------------+-----+-----+----------------------+-----+\r\n";
        ss << "Таблица 2\r\n" << line;
        ss << "|  j  |       Оператор       | f1j |  i  |        Операнд       | f2i |\r\n" << line;

        for (size_t k = 0; k < rows; ++k) {
            ss << "| " << pad_right(k < ops_v.size() ? to_string(k+1) + "." : "", 4);
            ss << "| " << fmt_cell(k < ops_v.size() ? ops_v[k].first : "", 21);
            ss << "| " << pad_right(k < ops_v.size() ? to_string(ops_v[k].second) : "", 4);
            ss << "| " << pad_right(k < opd_v.size() ? to_string(k+1) + "." : "", 4);
            ss << "| " << fmt_cell(k < opd_v.size() ? opd_v[k].first : "", 21);
            ss << "| " << pad_right(k < opd_v.size() ? to_string(opd_v[k].second) : "", 4) << "|\r\n";
        }
        ss << line;
        ss << "| n1 = " << pad_right(to_string(m.n1), 21) << "| N1 =" << pad_right(to_string(m.N1), 4);
        ss << "| n2 = " << pad_right(to_string(m.n2), 21) << "| N2 =" << pad_right(to_string(m.N2), 4) << "|\r\n";
        ss << "+----------------------------+-----+----------------------------+-----+\r\n";

        SetWindowTextW(hEdit, Utf8ToWide(ss.str()).c_str());

        int n = m.n1 + m.n2, N = m.N1 + m.N2;
        double V = (n > 0) ? N * (log(n) / log(2)) : 0;
        
        stringstream res;
        res << "Словарь программы n = " << m.n1 << " + " << m.n2 << " = " << n << "\r\n";
        res << "Длина программы N = " << m.N1 << " + " << m.N2 << " = " << N << "\r\n";
        res << "Объем программы V = " << N << " * log2(" << n << ") = " << fixed << setprecision(2) << V;
        SetWindowTextW(hStaticResult, Utf8ToWide(res.str()).c_str());
    }
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_CREATE) {
        CreateWindowW(L"BUTTON", L"Выбрать .rb файл и рассчитать", WS_VISIBLE | WS_CHILD, 10, 10, 300, 30, hwnd, (HMENU)1, NULL, NULL);
        hEdit = CreateWindowW(L"EDIT", L"", WS_VISIBLE | WS_CHILD | WS_BORDER | ES_MULTILINE | WS_VSCROLL | ES_READONLY, 10, 50, 760, 400, hwnd, NULL, NULL, NULL);
        hStaticResult = CreateWindowW(L"STATIC", L"Результаты появятся здесь...", WS_VISIBLE | WS_CHILD, 10, 460, 760, 80, hwnd, NULL, NULL, NULL);
        hFont = CreateFontW(17, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, FIXED_PITCH | FF_MODERN, L"Consolas");
        SendMessage(hEdit, WM_SETFONT, (WPARAM)hFont, TRUE);
        SendMessage(hStaticResult, WM_SETFONT, (WPARAM)hFont, TRUE);
    } else if (msg == WM_COMMAND && LOWORD(wp) == 1) {
        RunAnalysis(hwnd);
    } else if (msg == WM_DESTROY) {
        PostQuitMessage(0);
    } else return DefWindowProcW(hwnd, msg, wp, lp);
    return 0;
}

int WINAPI WinMain(HINSTANCE hI, HINSTANCE, LPSTR, int nC) {
    WNDCLASSW wc = {0}; wc.lpfnWndProc = WndProc; wc.hInstance = hI; wc.lpszClassName = L"HalsteadG";
    wc.hCursor = LoadCursor(NULL, IDC_ARROW); wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    RegisterClassW(&wc);
    CreateWindowW(L"HalsteadG", L"Анализатор Метрик Холстеда", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 100, 100, 800, 600, NULL, NULL, hI, NULL);
    MSG msg; while (GetMessageW(&msg, NULL, 0, 0)) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    return 0;
}
