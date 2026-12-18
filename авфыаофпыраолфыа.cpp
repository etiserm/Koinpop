#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <filesystem>
#include <cstdlib>
#ifdef _WIN32
#include <windows.h>
#endif
using namespace std;

struct Film {
    string name, time;
    int price;
};

struct Ticket {
    string user;
    int film, row, seat;
    bool active;
};

vector<Film> films;
vector<Ticket> tickets;
int rows, seats;
string hall, cashier;
string folder = "KinoData/";
string hashCode(string login, string code);

// Никита: загрузка данных
void loadData() {
    filesystem::create_directories(folder);
    if (!filesystem::exists(folder + "hall.txt"))
        ofstream(folder + "hall.txt") << u8"5 8 Большой зал\n";

    if (!filesystem::exists(folder + "films.txt"))
        ofstream(folder + "films.txt") << u8"12:00 350 Космос\n"
            << u8"15:00 400 Остров сокровищ\n18:00 500 Город огней\n";

    ifstream room(folder + "hall.txt");
    room >> rows >> seats;
    getline(room >> ws, hall);

    ifstream poster(folder + "films.txt");
    if (poster.peek() == 0xEF) poster.ignore(3);
    Film f;
    while (poster >> f.time >> f.price) {
        f.name.clear();
        getline(poster, f.name);
        f.name.erase(0, f.name.find_first_not_of(" \t\r"));
        if (!f.name.empty() && f.name.back() == '\r') f.name.pop_back();
#ifdef _WIN32
        if (!f.name.empty() && !MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, f.name.c_str(), -1, nullptr, 0)) {
            int n = MultiByteToWideChar(1251, 0, f.name.c_str(), -1, nullptr, 0);
            wstring title(n, 0);
            MultiByteToWideChar(1251, 0, f.name.c_str(), -1, title.data(), n);
            int size = WideCharToMultiByte(CP_UTF8, 0, title.c_str(), -1, nullptr, 0, nullptr, nullptr);
            string utf8(size, 0);
            WideCharToMultiByte(CP_UTF8, 0, title.c_str(), -1, utf8.data(), size, nullptr, nullptr);
            f.name = utf8.c_str();
        }
#endif
        if (f.name.find_first_not_of("? \t") == string::npos) {
            if (f.time == "12:00") f.name = u8"Космос";
            else if (f.time == "15:00") f.name = u8"Остров сокровищ";
            else if (f.time == "18:00") f.name = u8"Город огней";
            else f.name = u8"Сеанс " + f.time;
        }
        films.push_back(f);
    }

    ifstream users(folder + "users.txt");
    users >> cashier;
    ifstream sales(folder + "tickets.txt");
    Ticket t;
    while (sales >> t.user >> t.film >> t.row >> t.seat >> t.active)
        tickets.push_back(t);
}

// Никита: очистка экрана
void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    cout << "\033[2J\033[H";
#endif
}

// Никита: ввод строки
string input(string message) {
    cout << message;
    string s;
    if (!getline(cin, s)) exit(0);
    return s;
}

// Никита: ввод числа
int number(string message) {
    string s = input(message);
    if (s.empty() || s.size() > 6) return -1;
    for (char c : s)
        if (c < '0' || c > '9') return -1;
    return stoi(s);
}

// Никита: пауза
void pauseMenu() {
    input(u8"\nНажмите Enter для продолжения...");
}

// Николай: регистрация и вход
string account(int choice) {
    string login = input(u8"Логин: ");
    if (login.empty() || login.find_first_of(" \t") != string::npos) {
        cout << u8"Введите логин без пробелов.\n";
        return "";
    }
    string code = input(u8"Код (от 8 символов, ввод виден): ");
    clearScreen();
    int length = 0;
    for (unsigned char c : code) if (c < 128 || c >= 192) length++;
    if (length < 8 || code.find_first_not_of(" \t") == string::npos) {
        cout << u8"Слишком короткий или пустой код.\n";
        return "";
    }
    string hash = hashCode(login, code);
    ifstream file(folder + "users.txt");
    string name, saved;
    while (file >> name >> saved) {
        if (name != login) continue;
        if (choice == 1) cout << u8"Логин уже занят.\n";
        else if (hash == saved) return login;
        else cout << u8"Неверный код.\n";
        return "";
    }
    if (choice == 2) {
        cout << u8"Пользователь не найден.\n";
        return "";
    }
    ofstream out(folder + "users.txt", ios::app);
    out << login << " " << hash << endl;
    if (!out) { cout << u8"Ошибка записи.\n"; return ""; }
    if (cashier.empty()) cashier = login;
    return login;
}

// Хизри: афиша
void showFilms() {
    for (int i = 0; i < (int)films.size(); i++) {
        cout << u8"Сеанс №" << i + 1 << u8" — «" << films[i].name << u8"» | " << films[i].time
             << " | " << films[i].price << u8" руб.\n";
    }
}

// София: проверка занятости места
bool occupied(int film, int row, int seat) {
    for (Ticket t : tickets)
        if (t.active && t.film == film && t.row == row && t.seat == seat)
            return true;
    return false;
}

// София: схема зала
void showHall(int film) {
    cout << hall << u8" | Рядов: " << rows << u8" | Мест в ряду: " << seats << '\n';
    cout << u8"ЭКРАН\n       ";
    for (int j = 1; j <= seats; j++) {
        cout.width(3);
        cout << j;
    }
    for (int i = 1; i <= rows; i++) {
        cout << u8"\nРяд ";
        cout.width(3);
        cout << i;
        for (int j = 1; j <= seats; j++) {
            if (occupied(film, i, j)) cout << "[X]";
            else cout << "[.]";
        }
    }
    cout << u8"\n[.] свободно, [X] занято\n";
}

// Аким: сохранение билетов
void saveTickets() {
    ofstream out(folder + "tickets.txt");
    for (Ticket t : tickets)
        out << t.user << " " << t.film << " " << t.row << " " << t.seat << " " << t.active << '\n';
    out.close();
    if (!out) { cout << u8"Ошибка записи.\n"; exit(1); }
}

// София: покупка билета
void buyTicket(string user) {
    showFilms();
    int film = number(u8"Номер фильма: ");
    if (film < 1 || film > (int)films.size()) {
        cout << u8"Такого фильма нет.\n";
        return;
    }
    cout << u8"\nФильм: «" << films[film - 1].name << u8"» | Начало: " << films[film - 1].time << '\n';
    showHall(film);
    int row = number(u8"Ряд: ");
    int seat = number(u8"Место: ");
    if (row < 1 || row > rows || seat < 1 || seat > seats) {
        cout << u8"Такого места нет.\n";
        return;
    }
    if (occupied(film, row, seat)) {
        cout << u8"Место занято.\n";
        return;
    }
    tickets.push_back({user, film, row, seat, true});
    saveTickets();
    cout << u8"Билет на фильм «" << films[film - 1].name << u8"» куплен за " << films[film - 1].price << u8" руб.\n";
}

// Аким: возврат билета
void returnTicket(string user) {
    int n = number(u8"Номер билета: ");
    if (n < 1 || n > (int)tickets.size()) {
        cout << u8"Такого билета нет.\n";
        return;
    }
    Ticket& t = tickets[n - 1];
    if (t.user != user || !t.active) {
        cout << u8"Этот билет нельзя вернуть.\n";
        return;
    }
    t.active = false;
    saveTickets();
    cout << u8"Билет возвращён.\n";
}

// Николай: профиль и список билетов
int showTickets(string user) {
    int count = 0, sum = 0;
    for (int i = 0; i < (int)tickets.size(); i++) {
        Ticket t = tickets[i];
        if (user != "" && t.user != user) continue;
        Film f = films[t.film - 1];
        cout << u8"Билет " << i + 1 << " | " << t.user << " | " << f.name << u8" в " << f.time
             << u8" | Ряд " << t.row << u8" | Место " << t.seat << " | " << f.price << u8" руб.";
        if (t.active) sum += f.price;
        else cout << u8" | Возвращён";
        cout << '\n';
        count++;
    }
    if (count == 0) cout << u8"Билетов пока нет.\n";
    if (user == "") cout << u8"Выручка: " << sum << u8" руб.\n";
    return count;
}

// Никита: меню
void menu(string user) {
    while (true) {
        clearScreen();
        cout << u8"ПРОФИЛЬ: " << user << u8"\nМОИ БИЛЕТЫ\n";
        showTickets(user);
        cout << u8"\n1. Зал\n2. Афиша\n3. Купить билет\n4. Вернуть билет\n";
        if (user == cashier) cout << u8"5. Покупатели и продажи\n";
        cout << u8"0. Выйти из аккаунта\n";
        int n = number(u8"Выбор: ");
        clearScreen();
        if (n == 0) return;
        if (n == 1) cout << hall << u8" | Рядов: " << rows << u8" | Мест в ряду: " << seats << '\n';
        else if (n == 2) showFilms();
        else if (n == 3) buyTicket(user);
        else if (n == 4) {
            if (showTickets(user) > 0) returnTicket(user);
        }
        else if (n == 5 && user == cashier) {
            ifstream file(folder + "users.txt");
            string login, hash;
            while (file >> login >> hash) cout << login << '\n';
            showTickets("");
        }
        else cout << u8"Нет такого пункта.\n";
        pauseMenu();
    }
}

// Никита: главная функция
int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif
    loadData();
    if (rows < 1 || rows > 99 || seats < 1 || seats > 99 || films.empty()) {
        cout << u8"Проверьте зал и афишу в KinoData.\n";
        return 1;
    }
    for (Ticket t : tickets)
        if (t.film < 1 || t.film > (int)films.size()) {
            cout << u8"В афише нет фильма из билета.\n";
            return 1;
        }
    while (true) {
        clearScreen();
        cout << u8"КИНОТЕАТР\n1. Регистрация\n2. Войти\n0. Выход\n";
        int n = number(u8"Выбор: ");
        if (n == 0) return 0;
        if (n != 1 && n != 2) {
            cout << u8"Нет такого пункта.\n";
            pauseMenu();
            continue;
        }
        string user = account(n);
        if (user.empty()) pauseMenu();
        else menu(user);
    }
}

// Никита: защита кода
string hashCode(string login, string code) {
    unsigned long long h = 14695981039346656037ULL;
    string text = login + ":" + code;
    for (unsigned char c : text) {
        h = h ^ c;
        h = h * 1099511628211ULL;
    }
    return to_string(h);
}
