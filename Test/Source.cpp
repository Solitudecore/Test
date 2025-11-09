#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <ctime>
#include <iomanip>
#include <cctype>
#include <cstdlib>
using namespace std;

const string USERS_FILE = "users.txt";
const string FOODS_FILE = "foods.txt";
const string INGREDIENTS_FILE = "ingredients.txt";
const string BUDGET_FILE = "budget.txt";
const string ORDERS_FILE = "orders.txt";
const string LOG_FILE = "log.txt";

static bool g_overrideDateTime = false;
static string g_overrideDate = "";
static string g_overrideTime = "";

void clearScreen() {
#if defined(_WIN32) || defined(_WIN64)
    system("cls");
#else
    system("clear");
#endif
}
#define RESET   "\033[0m"
#define RED     "\033[31m"
#define GREEN   "\033[32m"
#define YELLOW  "\033[33m"
#define BLUE    "\033[34m"
#define MAGENTA "\033[35m"
#define CYAN    "\033[36m"
#define WHITE   "\033[37m"
#define BOLD    "\033[1m"
#define UNDERLINE "\033[4m"

string currentTimestamp() {
    if (g_overrideDateTime && !g_overrideDate.empty() && !g_overrideTime.empty()) {
        return g_overrideDate + " " + g_overrideTime;
    }

    time_t t = time(nullptr);
    tm tmv;
#if defined(_WIN32) || defined(_WIN64)
    localtime_s(&tmv, &t);
#else
    localtime_r(&t, &tmv);
#endif
    char buf[64];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &tmv);
    return string(buf);
}

string currentDate() {
    string ts = currentTimestamp();
    if (ts.size() >= 10) return ts.substr(0, 10);
    return "";
}

string currentMonth() {
    string ts = currentTimestamp();
    if (ts.size() >= 7) return ts.substr(0, 7);
    return "";
}

void appendLog(const string& msg) {
    ofstream f(LOG_FILE.c_str(), ios::app);
    if (!f.is_open()) return;
    f << "[" << currentTimestamp() << "] " << msg << "\n";
    f.close();
}

int getNumericChoice() {
    string input;
    getline(cin >> ws, input);
    if (input.empty()) {
        cout << "Xeta: Secim bos ola bilmez!" << endl;
        return -1;
    }
    for (char c : input) {
        if (!isdigit(static_cast<unsigned char>(c))) {
            cout << BOLD << RED << "Xeta: Secim yalniz reqemlerden ibaret olmalidir!" << RESET << endl;
            return -1;
        }
    }
    try {
        return stoi(input);
    }
    catch (...) {
        cout << "Xeta: Secim uygun deyil!" << endl;
        return -1;
    }
}

double getDoubleInput(const string& prompt) {
    while (true) {
        cout << prompt;
        string s;
        getline(cin >> ws, s);
        if (s.empty()) { cout << BOLD << RED << "Xeta: Bos daxil edilmez.\n" << RESET; continue; }
        try {
            size_t idx;
            double v = stod(s, &idx);
            if (idx != s.size()) { cout << BOLD << RED << "Xeta: Tam ve ya onluq reqem daxil edin.\n" << RESET; continue; }
            return v;
        }
        catch (...) {
            cout << BOLD << RED << "Xeta: Reqem formatinda daxil edin (mes: 12.5).\n" << RESET;
        }
    }
}

double getPositiveDouble(const string& prompt) {
    while (true) {
        double v = getDoubleInput(prompt);
        if (v <= 0.0) { cout << BOLD << RED << "Xeta: Musbet deyer daxil edin.\n" << RESET; continue; }
        return v;
    }
}

bool isValidName(const string& name) {
    if (name.empty()) return false;
    for (char c : name) {
        if (!(isalpha(static_cast<unsigned char>(c)) || c == ' ' || c == '-')) return false;
    }
    return true;
}

class FoodIngredient {
public:
    string name;
    double quantity;
    FoodIngredient(const string& n = "", double q = 0.0) : name(n), quantity(q) {}
    string toString() const {
        stringstream ss; ss << name << ":" << fixed << setprecision(3) << quantity;
        return ss.str();
    }
};

class Ingredient {
public:
    string name;
    double quantity;
    double pricePerUnit;
    string unit;
    Ingredient(const string& n = "", double q = 0.0, double p = 0.0, const string& u = "KG")
        : name(n), quantity(q), pricePerUnit(p), unit(u) {
    }
    string toString() const {
        stringstream ss;
        ss << name << "," << fixed << setprecision(6) << quantity << "," << fixed << setprecision(6) << pricePerUnit << "," << unit;
        return ss.str();
    }
};

class Food {
public:
    string name;
    double price;
    string info;
    vector<FoodIngredient> ingredients;
    Food(const string& n = "", double p = 0.0, const string& i = "") : name(n), price(p), info(i) {}
    string toString() const {
        stringstream ss;
        ss << name << "," << fixed << setprecision(2) << price << "," << info;
        for (size_t k = 0; k < ingredients.size(); ++k) {
            ss << ";" << ingredients[k].toString();
        }
        return ss.str();
    }
};

class User {
public:
    string username;
    string password;
    string role;
    User(const string& u = "", const string& p = "", const string& r = "") : username(u), password(p), role(r) {}
    string toString() const { return username + "," + password + "," + role; }
};

class OrderItem {
public:
    string foodName;
    vector<FoodIngredient> customIngredients;
    OrderItem(const string& f = "") : foodName(f) {}
    string toString() const {
        string s = foodName;
        for (size_t i = 0; i < customIngredients.size(); ++i) {
            s += "~" + customIngredients[i].toString();
        }
        return s;
    }
};

class Order {
public:
    string orderId;
    string username;
    vector<OrderItem> items;
    double totalAmount;
    string status;
    string timestamp;

    Order() : totalAmount(0.0), status("Yeni"), timestamp(currentTimestamp()) {}

    string toString() const {
        stringstream ss;
        ss << orderId << "," << username << "," << fixed << setprecision(2) << totalAmount << "," << status << "," << timestamp;
        for (size_t i = 0; i < items.size(); ++i) {
            ss << "|" << items[i].toString();
        }
        return ss.str();
    }

    static Order fromString(const string& line) {
        Order o;
        o.items.clear();
        stringstream ss(line);
        if (!getline(ss, o.orderId, ',')) return o;
        if (!getline(ss, o.username, ',')) return o;
        string amtStr;
        if (!getline(ss, amtStr, ',')) return o;
        o.totalAmount = 0.0;
        if (!amtStr.empty()) {
            try { o.totalAmount = stod(amtStr); }
            catch (...) {}
        }
        if (!getline(ss, o.status, ',')) return o;
        string rest;
        if (!getline(ss, rest)) rest = "";
        size_t firstPipe = rest.find('|');
        if (firstPipe == string::npos) {
            o.timestamp = rest;
        }
        else {
            o.timestamp = rest.substr(0, firstPipe);
            string itemsSection = rest.substr(firstPipe + 1);
            stringstream its(itemsSection);
            string itemToken;
            while (getline(its, itemToken, '|')) {
                if (itemToken.empty()) continue;
                OrderItem it;
                size_t pos = itemToken.find('~');
                if (pos == string::npos) it.foodName = itemToken;
                else {
                    it.foodName = itemToken.substr(0, pos);
                    string restPairs = itemToken.substr(pos + 1);
                    stringstream rss(restPairs);
                    string pair;
                    while (getline(rss, pair, '~')) {
                        size_t colon = pair.find(':');
                        if (colon != string::npos) {
                            string iname = pair.substr(0, colon);
                            double q = 0.0;
                            try { q = stod(pair.substr(colon + 1)); }
                            catch (...) {}
                            it.customIngredients.push_back(FoodIngredient(iname, q));
                        }
                    }
                }
                o.items.push_back(it);
            }
        }
        return o;
    }
};

class RestaurantManager {
private:
    vector<User> users;
    vector<Food> menu;
    vector<Ingredient> warehouse;
    vector<Order> orders;
    double budget;
    User* loggedInUser;
    long long nextOrderId;

public:
    RestaurantManager() : budget(0.0), loggedInUser(nullptr), nextOrderId(1000) {
        loadAll();
    }
    ~RestaurantManager() {
        saveAll();
    }

    int findUserIndex(const string& uname) const {
        for (size_t i = 0; i < users.size(); ++i) if (users[i].username == uname) return (int)i;
        return -1;
    }
    int findFoodIndex(const string& fname) const {
        for (size_t i = 0; i < menu.size(); ++i) if (menu[i].name == fname) return (int)i;
        return -1;
    }
    int findIngredientIndex(const string& iname) const {
        for (size_t i = 0; i < warehouse.size(); ++i) if (warehouse[i].name == iname) return (int)i;
        return -1;
    }

    void loadUsers() {
        users.clear();
        ifstream f(USERS_FILE.c_str());
        if (!f.is_open()) { appendLog("loadUsers: users file not found."); return; }
        string line;
        while (getline(f, line)) {
            if (line.empty()) continue;
            stringstream ss(line);
            string u, p, r;
            getline(ss, u, ',');
            getline(ss, p, ',');
            getline(ss, r, ',');
            users.push_back(User(u, p, r));
        }
        f.close();
    }

    void saveUsers() const {
        ofstream f(USERS_FILE.c_str());
        if (!f.is_open()) { appendLog("saveUsers: failed to open users file."); return; }
        for (size_t i = 0; i < users.size(); ++i) f << users[i].toString() << "\n";
        f.close();
    }

    void loadFoods() {
        menu.clear();
        ifstream f(FOODS_FILE.c_str());
        if (!f.is_open()) { appendLog("loadFoods: foods file not found."); return; }
        string line;
        while (getline(f, line)) {
            if (line.empty()) continue;
            stringstream ss(line);
            Food food;
            getline(ss, food.name, ',');
            string priceStr; getline(ss, priceStr, ',');
            double price_val = 0.0;
            try { price_val = stod(priceStr); }
            catch (...) {}
            food.price = price_val;
            getline(ss, food.info, ',');
            string ingList; getline(ss, ingList);
            if (!ingList.empty()) {
                stringstream iss(ingList);
                string token;
                while (getline(iss, token, ';')) {
                    if (token.empty()) continue;
                    size_t colon = token.find(':');
                    if (colon != string::npos) {
                        string iname = token.substr(0, colon);
                        double qty = 0.0;
                        try { qty = stod(token.substr(colon + 1)); }
                        catch (...) {}
                        food.ingredients.push_back(FoodIngredient(iname, qty));
                    }
                }
            }
            menu.push_back(food);
        }
        f.close();
    }

    void saveFoods() const {
        ofstream f(FOODS_FILE.c_str());
        if (!f.is_open()) { appendLog("saveFoods: failed to open foods file."); return; }
        for (size_t i = 0; i < menu.size(); ++i) f << menu[i].toString() << "\n";
        f.close();
    }

    void loadIngredients() {
        warehouse.clear();
        ifstream f(INGREDIENTS_FILE.c_str());
        if (!f.is_open()) { appendLog("loadIngredients: ingredients file not found."); return; }
        string line;
        while (getline(f, line)) {
            if (line.empty()) continue;
            stringstream ss(line);
            string n, q, p, u;
            getline(ss, n, ',');
            getline(ss, q, ',');
            getline(ss, p, ',');
            getline(ss, u, ',');
            double qty = 0.0, price = 0.0;
            try { qty = stod(q); }
            catch (...) {}
            try { price = stod(p); }
            catch (...) {}
            warehouse.push_back(Ingredient(n, qty, price, u));
        }
        f.close();
    }

    void saveIngredients() const {
        ofstream f(INGREDIENTS_FILE.c_str());
        if (!f.is_open()) { appendLog("saveIngredients: failed to open ingredients file."); return; }
        for (size_t i = 0; i < warehouse.size(); ++i) f << warehouse[i].toString() << "\n";
        f.close();
    }

    void loadBudget() {
        budget = 0.0;
        ifstream f(BUDGET_FILE.c_str());
        if (!f.is_open()) { budget = 0.0; appendLog("loadBudget: budget file not found."); return; }
        f >> budget;
        if (f.fail()) { budget = 0.0; appendLog("loadBudget: failed to read budget."); }
        f.close();
    }

    void saveBudget() const {
        ofstream f(BUDGET_FILE.c_str());
        if (!f.is_open()) { appendLog("saveBudget: failed to open budget file."); return; }
        f << fixed << setprecision(2) << budget << "\n";
        f.close();
    }

    void loadOrders() {
        orders.clear();
        ifstream f(ORDERS_FILE.c_str());
        if (!f.is_open()) { appendLog("loadOrders: orders file not found."); nextOrderId = 1001; return; }
        string line;
        long long maxId = 1000;
        while (getline(f, line)) {
            if (line.empty()) continue;
            Order o = Order::fromString(line);
            orders.push_back(o);
            try {
                long long currentId = stoll(o.orderId);
                if (currentId > maxId) maxId = currentId;
            }
            catch (...) {}
        }
        f.close();
        nextOrderId = maxId + 1;
    }

    void saveOrders() const {
        ofstream f(ORDERS_FILE.c_str());
        if (!f.is_open()) { appendLog("saveOrders: failed to open orders file."); return; }
        for (size_t i = 0; i < orders.size(); ++i) f << orders[i].toString() << "\n";
        f.close();
    }

    void loadAll() {
        loadUsers();
        loadFoods();
        loadIngredients();
        loadBudget();
        loadOrders();
        appendLog("loadAll: data loaded");
    }
    void saveAll() {
        saveUsers();
        saveFoods();
        saveIngredients();
        saveBudget();
        saveOrders();
        appendLog("saveAll: data saved");
    }

    User* login(const string& uname, const string& pass) {
        for (size_t i = 0; i < users.size(); ++i) {
            if (users[i].username == uname && users[i].password == pass) {
                loggedInUser = &users[i];
                appendLog("login: user " + uname + " logged in");
                return loggedInUser;
            }
        }
        return nullptr;
    }

    bool registerUser(const string& uname, const string& pass) {
        if (findUserIndex(uname) != -1) return false;
        users.push_back(User(uname, pass, "user"));
        saveUsers();
        appendLog("registerUser: new user " + uname);
        return true;
    }

    void logout() {
        if (loggedInUser != nullptr) {
            appendLog("logout: user " + loggedInUser->username + " logged out");
            loggedInUser = nullptr;
        }
    }

    User* getCurrentUser() const { return loggedInUser; }

    bool addFood(const string& name, double price, const string& info, const vector<FoodIngredient>& ings) {
        if (name.empty()) { cerr << "XETA: Yemek adi bos ola bilmez." << endl; return false; }
        if (findFoodIndex(name) != -1) { cerr << "XETA: Bu adda yemek artiq var." << endl; return false; }
        if (ings.size() == 0) { cerr << "XETA: Yemeyin mutleq ingrediyenti olmalidir." << endl; return false; }
        Food f(name, price, info); f.ingredients = ings;
        menu.push_back(f);
        saveFoods();
        appendLog("addFood: " + name + " price:" + to_string(price));
        return true;
    }

    bool updateIngredientStock(const string& name, double qty, double pricePerUnit = 0.0, const string& unit = "KG") {
        if (qty <= 0) { cerr << "XETA: Miqdar musbet olmalidir." << endl; return false; }
        int idx = findIngredientIndex(name);
        if (idx != -1) {
            double usedUnitPrice = warehouse[idx].pricePerUnit;
            if (usedUnitPrice <= 0.0 && pricePerUnit > 0.0) {
                usedUnitPrice = pricePerUnit;
                warehouse[idx].pricePerUnit = pricePerUnit;
            }
            double cost = usedUnitPrice * qty;
            warehouse[idx].quantity += qty;
            budget -= cost;
            saveIngredients(); saveBudget();
            appendLog("updateIngredientStock: +" + to_string(qty) + " " + unit + " of " + name + " (cost " + to_string(cost) + ")");
            return true;
        }
        else {
            if (pricePerUnit <= 0.0) { cerr << "XETA: Yeni ingredient ucun qiymet daxil edilmeli." << endl; return false; }
            double cost = pricePerUnit * qty;
            warehouse.push_back(Ingredient(name, qty, pricePerUnit, unit));
            budget -= cost;
            saveIngredients(); saveBudget();
            appendLog("updateIngredientStock: NEW " + name + " qty:" + to_string(qty) + " unitPrice:" + to_string(pricePerUnit));
            return true;
        }
    }

    bool isFoodAvailable(const string& foodName, const vector<FoodIngredient>* custom = nullptr) const {
        int fidx = findFoodIndex(foodName);
        if (fidx == -1) return false;
        const vector<FoodIngredient>& need = (custom == nullptr) ? menu[fidx].ingredients : *custom;
        for (size_t i = 0; i < need.size(); ++i) {
            int ix = findIngredientIndex(need[i].name);
            double stock = 0.0;
            if (ix != -1) stock = warehouse[ix].quantity;
            if (stock < need[i].quantity - 1e-9) return false;
        }
        return true;
    }

    bool processOrder(Order& order) {
        for (size_t i = 0; i < order.items.size(); ++i) {
            int fidx = findFoodIndex(order.items[i].foodName);
            if (fidx == -1) { appendLog("processOrder: unknown food " + order.items[i].foodName); cerr << "XETA: Namelum yemek: " << order.items[i].foodName << endl; return false; }
            const vector<FoodIngredient>& need = (order.items[i].customIngredients.empty()) ? menu[fidx].ingredients : order.items[i].customIngredients;
            if (!isFoodAvailable(order.items[i].foodName, &need)) {
                appendLog("processOrder: insufficient ingredients for " + order.items[i].foodName);
                cerr << "XETA: Ingredient catismazligi: " << order.items[i].foodName << endl;
                return false;
            }
        }

        order.orderId = to_string(nextOrderId++);
        order.timestamp = currentTimestamp();

        for (size_t i = 0; i < order.items.size(); ++i) {
            const vector<FoodIngredient>& need = (order.items[i].customIngredients.empty()) ? menu[findFoodIndex(order.items[i].foodName)].ingredients : order.items[i].customIngredients;
            for (size_t j = 0; j < need.size(); ++j) {
                int ix = findIngredientIndex(need[j].name);
                if (ix != -1) {
                    warehouse[ix].quantity -= need[j].quantity;
                    if (warehouse[ix].quantity < 0) warehouse[ix].quantity = 0;
                }
            }
        }

        budget += order.totalAmount;
        order.status = "Tamamlandi";
        orders.push_back(order);
        saveIngredients(); saveBudget(); saveOrders();

        appendLog("processOrder: order " + order.orderId + " by " + order.username + " total " + to_string(order.totalAmount));
        return true;
    }

    void viewMenuAdmin() const {
        cout << BOLD << CYAN << "\n------  Admin Menyu  ------\n" << RESET;
        for (size_t i = 0; i < menu.size(); ++i) {
            const Food& f = menu[i];
            cout << "---------------------------------\n";
            cout << "Yemek: " << f.name << " (" << f.price << " AZN)\n";
            cout << "Melumat: " << f.info << "\n";
            cout << "Ingrediyentler:\n";
            for (size_t j = 0; j < f.ingredients.size(); ++j) {
                const FoodIngredient& ig = f.ingredients[j];
                int idx = findIngredientIndex(ig.name);
                double stock = 0.0; string unit = "KG";
                if (idx != -1) { stock = warehouse[idx].quantity; unit = warehouse[idx].unit; }
                cout << " - " << ig.name << ": " << ig.quantity << " " << unit << " (Sklad: " << stock << ")\n";
            }
            bool avail = isFoodAvailable(f.name);
            cout << "Veziyyet: " << (avail ? "Movcuddur" : "Catismir") << "\n";
        }
        cout << "---------------------------------\n";
    }

    void viewStatistics() const {
        cout << BLUE << "\n------------------ Restoran Statistikasi ------------------ \n" << RESET;
        cout << "Cari Bucce: " << budget << " AZN\n";
        cout << "\nSklad:\n";
        for (size_t i = 0; i < warehouse.size(); ++i) {
            cout << "- " << warehouse[i].name << ": " << warehouse[i].quantity << " " << warehouse[i].unit << " (unitPrice:" << warehouse[i].pricePerUnit << ")\n";
        }

        double totalRevenueFromOrders = 0.0;
        for (size_t i = 0; i < orders.size(); ++i) if (orders[i].status == "Tamamlandi") totalRevenueFromOrders += orders[i].totalAmount;
        cout << "\nUmumi qazanc (tamamlanmis sifarisler): " << totalRevenueFromOrders << " AZN\n";


        string today = currentDate();
        string thisMonth = currentMonth();
        double dayRev = 0.0, monthRev = 0.0;
        for (size_t i = 0; i < orders.size(); ++i) {
            if (orders[i].status != "Tamamlandi") continue;
            if (orders[i].timestamp.size() >= 10) {
                string d = orders[i].timestamp.substr(0, 10);
                if (d == today) dayRev += orders[i].totalAmount;
            }
            if (orders[i].timestamp.size() >= 7) {
                string m = orders[i].timestamp.substr(0, 7);
                if (m == thisMonth) monthRev += orders[i].totalAmount;
            }
        }
        cout << "Bugun qazanclar: " << dayRev << " AZN\n";
        cout << "Bu ay qazanclar: " << monthRev << " AZN\n";
    }

    void viewMenuUser() const {
        cout << BOLD << CYAN << "\n-------- Menyu  (Movcud Olanlar) ---------\n" << RESET;
        bool any = false;
        for (size_t i = 0; i < menu.size(); ++i) {
            if (isFoodAvailable(menu[i].name)) {
                cout << "- " << menu[i].name << " (" << menu[i].price << " AZN) -> " << menu[i].info << "\n";
                any = true;
            }
        }
        if (!any) cout << "Hazirda menyuda movcud yemek yoxdur.\n";
    }

    void viewUserHistory(const string& username) const {
        cout << "\n--- sifaris tarixi (" << username << ") ---\n";
        bool any = false;
        for (size_t i = 0; i < orders.size(); ++i) {
            if (orders[i].username == username) {
                any = true;
                cout << "--------------------------------\n";
                cout << "ID: " << orders[i].orderId << "\n";
                cout << "Tarix: " << orders[i].timestamp << "\n";
                cout << "Mebleg: " << orders[i].totalAmount << " AZN\n";
                cout << "Status: " << orders[i].status << "\n";
                cout << "Mehsullar:\n";
                for (size_t j = 0; j < orders[i].items.size(); ++j) {
                    cout << " - " << orders[i].items[j].foodName;
                    if (orders[i].items[j].customIngredients.size() > 0) {
                        cout << " (Custom: ";
                        for (size_t k = 0; k < orders[i].items[j].customIngredients.size(); ++k) {
                            cout << orders[i].items[j].customIngredients[k].name << ":" << orders[i].items[j].customIngredients[k].quantity;
                            if (k + 1 < orders[i].items[j].customIngredients.size()) cout << ", ";
                        }
                        cout << ")";
                    }
                    cout << "\n";
                }
            }
        }
        if (!any) cout << "Hec bir sifaris tapilmadi.\n";
    }

    const vector<Food>& getMenu() const { return menu; }
    double getBudget() const { return budget; }
    int public_findIngredientIndex(const string& n) const { return findIngredientIndex(n); }
};

vector<FoodIngredient> promptForIngredients() {
    vector<FoodIngredient> res;
    char more = 'y';
    while (more == 'y' || more == 'Y') {
        string iname;
        do {
            cout << "  Ingrediyent adi: ";
            getline(cin >> ws, iname);
            if (!isValidName(iname)) cout << "  Xeta: Ad yalniz herf, bosluq veya '-' daxil ede biler. Tekrar cehd edin.\n";
        } while (!isValidName(iname));
        double qty = getPositiveDouble("  Miqdari (KG/eded): ");
        res.push_back(FoodIngredient(iname, qty));

        while (true) {
            cout << "Daha bir ingrediyent elave et (y/n)? ";
            string ans;
            getline(cin >> ws, ans);
            if (ans.empty()) continue;
            char c = ans[0];
            if (c == 'y' || c == 'Y') { more = 'y'; break; }
            else if (c == 'n' || c == 'N') { more = 'n'; break; }
            else cout << "Xeta: y veya n daxil edin.\n";
        }
    }
    return res;
}

void adminMenu(RestaurantManager& manager) {
    int choice = -1;
    while (true) {
        cout << BOLD << BLUE << "\n---           -----   Admin Paneli    -----                    ---\n" << RESET << endl;
        cout << "1. Menyuya bax (ingrediyentlerle)\n";
        cout << "2. Yeni yemek elave et\n";
        cout << "3. Ingrediyent stokunu yenile (yeni/artir)\n";
        cout << "4. Statistikaya bax\n";
        cout << RED << BOLD << "|    0. EXIT                    |" << RESET << endl;
        cout << "Secim: ";
        choice = getNumericChoice();
        if (choice == -1) continue;

        if (choice == 1) manager.viewMenuAdmin();
        else if (choice == 2) {
            string name, info; double price;
            cout << "Yemek adi: ";
            getline(cin >> ws, name);
            price = getPositiveDouble("Qiymet (AZN): ");
            cout << "Melumat (qisa): ";
            getline(cin >> ws, info);
            vector<FoodIngredient> ings = promptForIngredients();
            if (manager.addFood(name, price, info, ings)) cout << "Yemek elave olundu.\n";
        }
        else if (choice == 3) {
            string iname, unit; double qty, upr;
            do {
                cout << "Ingrediyent adi: ";
                getline(cin >> ws, iname);
                if (!isValidName(iname)) cout << "Xeta: Ad yalniz herf, bosluq veya '-' olmalidir.\n";
            } while (!isValidName(iname));

            qty = getPositiveDouble("Artirilacaq miqdar: ");
            int idx = manager.public_findIngredientIndex(iname);
            if (idx == -1) {
                upr = getPositiveDouble("Yeni ingrediyent. Vahid qiymeti (AZN): ");
                cout << "Vahid (KG/eded): ";
                getline(cin >> ws, unit);
                if (manager.updateIngredientStock(iname, qty, upr, unit)) cout << "Yeni ingredient elave olundu.\n";
            }
            else {
                if (manager.updateIngredientStock(iname, qty)) cout << "Sklad yenilendi.\n";
            }
        }
        else if (choice == 4) manager.viewStatistics();
        else if (choice == 0) { manager.logout(); cout << "Admin cixdi.\n"; break; }
        else cout << RED << "Yanlis secim.\n" << RESET;
    }
}

class Cart {
public:
    struct CartItem { OrderItem it; double price; };
    vector<CartItem> items;
    double totalPrice;
    Cart() : totalPrice(0.0) {}
    void addItem(const string& fname, double price) { items.push_back({ OrderItem(fname), price }); totalPrice += price; }
    bool removeItem(size_t idx) {
        if (idx < items.size()) {
            totalPrice -= items[idx].price;
            if (totalPrice < 0) totalPrice = 0;
            items.erase(items.begin() + idx);
            return true;
        }
        return false;
    }
};

void userMenu(RestaurantManager& manager) {
    Cart cart;
    int choice = -1;
    User* cur = manager.getCurrentUser();
    if (!cur) { cout << RED << "XETA: Istifadeci daxil olmayib.\n" << RESET; return; }
    while (true) {
        cout << BLUE << "\n--- Istifadeci Paneli (" << cur->username << ") ---\n" << RESET;
        cout << "1. Menyuya bax ve sebete elave et\n";
        cout << "2. Sebete bax (icerik: " << cart.items.size() << ", total: " << cart.totalPrice << " AZN)\n";
        cout << "3. Sifaris tarixi\n";
        cout << RED << "0. Cix\n";
        cout << MAGENTA << "Secim: " << RESET;
        choice = getNumericChoice();
        if (choice == -1) continue;

        if (choice == 1) {
            manager.viewMenuUser();
            string fname;
            cout << "Sebete elave etmek istediyiniz yemeyin adini daxil edin (0 ile cixa bilersiniz): ";
            getline(cin >> ws, fname);
            if (fname != "0") {
                const vector<Food>& menu = manager.getMenu();
                int fidx = -1;
                for (size_t i = 0; i < menu.size(); ++i) if (menu[i].name == fname) { fidx = (int)i; break; }
                if (fidx == -1) { cout << "Yemek tapilmadi.\n"; continue; }
                if (!manager.isFoodAvailable(fname)) { cout << "Hazirda bu yemek movcud deyil.\n"; continue; }
                cart.addItem(fname, menu[fidx].price);
                cout << "Sebete elave olundu: " << fname << "\n";
            }
        }
        else if (choice == 2) {
            if (cart.items.size() == 0) { cout << "Sebet bosdur.\n"; continue; }
            cout << BOLD << "\n--- Sebet ---\n" << RESET;
            for (size_t i = 0; i < cart.items.size(); ++i) {
                const string& fname = cart.items[i].it.foodName;
                double price = cart.items[i].price;
                cout << (i + 1) << ". " << fname << " - " << price << " AZN\n";
            }
            cout << "Umumi: " << cart.totalPrice << " AZN\n";
            cout << "Emeliyyat (1-cixar, 2-deyis, 3-tesdiqle/ode, 0-geri): ";
            int sc = getNumericChoice();
            if (sc == -1) continue;
            if (sc == 1) {
                cout << "Cixarilacaq nomre: ";
                int id = getNumericChoice();
                if (id == -1) continue;
                if (id >= 1 && (size_t)id <= cart.items.size()) {
                    cart.removeItem((size_t)id - 1);
                    cout << BOLD << GREEN << "Ugurla cixardi.\n";
                }
                else cout << RED << "Yanlis nomre.\n" << RESET;
            }
            else if (sc == 2) {
                cout << YELLOW << "Deyisilecek nomre: " << RESET;
                int id = getNumericChoice();
                if (id == -1) continue;
                if (id >= 1 && (size_t)id <= cart.items.size()) {
                    string fname = cart.items[id - 1].it.foodName;
                    const vector<Food>& menu = manager.getMenu();
                    int fidx = -1;
                    for (size_t j = 0; j < menu.size(); ++j) if (menu[j].name == fname) { fidx = (int)j; break; }
                    if (fidx == -1) { cout << "Food error.\n"; continue; }
                    vector<FoodIngredient> custom;
                    cout << YELLOW << "Ingrediyentleri deyisin. Cari miqdarlar gosterilir. Yeni miqdar daxil edin.\n" << RESET;
                    for (size_t k = 0; k < menu[fidx].ingredients.size(); ++k) {
                        cout << " - " << menu[fidx].ingredients[k].name << " (cari: " << menu[fidx].ingredients[k].quantity << "): ";
                        double nq = getDoubleInput("");
                        if (nq <= 0) nq = menu[fidx].ingredients[k].quantity;
                        custom.push_back(FoodIngredient(menu[fidx].ingredients[k].name, nq));
                    }
                    if (manager.isFoodAvailable(fname, &custom)) {
                        cart.items[id - 1].it.customIngredients = custom;
                        cout << "Ugurla deyisildi.\n";
                    }
                    else {
                        cout << BOLD << RED << "XETA: Ingrediyent catismazliqi, deyisiklik qebul olunmadi.\n" << RESET;
                    }
                }
                else cout << "Yanlis nomre.\n";
            }
            else if (sc == 3) {
                Order o;
                o.username = manager.getCurrentUser()->username;
                o.items.clear();
                for (size_t i = 0; i < cart.items.size(); ++i) o.items.push_back(cart.items[i].it);
                o.totalAmount = cart.totalPrice;
                if (manager.processOrder(o)) {
                    cout << "Odenis ugurlu. Sifaris ID: " << o.orderId << "\n";
                    cart.items.clear(); cart.totalPrice = 0.0;
                }
                else {
                    cout << "Sifaris tamamlanmadi.\n";
                }
            }
            else if (sc == 0) {}
            else cout << "Yanlis emeliyyat.\n";
        }
        else if (choice == 3) manager.viewUserHistory(cur->username);
        else if (choice == 0) { manager.logout(); cout << "Cixildi.\n"; break; }
        else cout << "Yanlis secim.\n";
    }
}

static bool isDigits(const string& s) {
    for (char c : s) if (!isdigit(static_cast<unsigned char>(c))) return false;
    return true;
}

void askForCustomDateTime() {
    cout << "Proqram bashlayanda oz tarix ve saatinizi avtomatik daxil etmek ucun (n) daxil edin! (y/n)?: ";
    string ans; getline(cin >> ws, ans);
    if (ans.empty() || (ans[0] != 'y' && ans[0] != 'Y')) {
        g_overrideDateTime = false;
        return;
    }

    cout << "Tarix daxil edin (form: YYYYMMDD, mes: 20250120) ve Enter - bos saxlamaq ucun: ";
    string d; getline(cin >> ws, d);
    if (!d.empty() && d.size() == 8 && isDigits(d)) {
        string yyyy = d.substr(0, 4);
        string mm = d.substr(4, 2);
        string dd = d.substr(6, 2);
        g_overrideDate = yyyy + "-" + mm + "-" + dd;
    }
    else if (!d.empty()) {
        if (d.size() == 10 && d[4] == '-' && d[7] == '-') g_overrideDate = d;
        else {
            cout << "Tarix format yoxdu. Real vaxtdan istifade edilecek.\n";
            g_overrideDate.clear();
        }
    }
    else {
        g_overrideDate.clear();
    }

    cout << "Saat daxil edin (form: HHMM, mes: 2062 -> 20:62) ve Enter - bos saxlamaq ucun: ";
    string t; getline(cin >> ws, t);
    if (!t.empty() && t.size() == 4 && isDigits(t)) {
        string hh = t.substr(0, 2);
        string mi = t.substr(2, 2);
        g_overrideTime = hh + ":" + mi + ":00";
    }
    else if (!t.empty()) {
        if (t.size() == 5 && t[2] == ':') g_overrideTime = t + ":00";
        else if (t.size() == 8 && t[2] == ':' && t[5] == ':') g_overrideTime = t;
        else {
            cout << "Saat format yoxdu. Real vaxtdan istifade edilecek.\n";
            g_overrideTime.clear();
        }
    }
    else {
        g_overrideTime.clear();
    }

    if (!g_overrideDate.empty() && !g_overrideTime.empty()) {
        g_overrideDateTime = true;
        cout << "Override vaxt set olundu: " << g_overrideDate << " " << g_overrideTime << "\n";
    }
    else {
        g_overrideDateTime = false;
    }
}

int main() {
    {
        ifstream f(USERS_FILE.c_str());
        bool empty = true;
        if (f.is_open()) {
            string line;
            if (getline(f, line)) empty = false;
            f.close();
        }
        if (empty) {
            ofstream of(USERS_FILE.c_str(), ios::app);
            if (of.is_open()) {
                of << "admin,adminpass,admin\n";
                of.close();
            }
        }
    }

    askForCustomDateTime();

    clearScreen();

    RestaurantManager manager;

    int mainChoice = -1;
    while (true) {
        clearScreen();
        cout << BOLD << CYAN << "\n******~ RESTORAN IDARE SISTEMI ~******\n" << RESET;
        cout << YELLOW << "Cari zaman: " << WHITE << currentTimestamp() << "\n\n";
        cout << "1.|            Daxil ol            |\n";
        cout << "2.|            Qeydiyyat           |\n";
        cout << RED << "0.|              EXIT              |\n";
        cout << YELLOW << "~~Secim: " << RESET;

        mainChoice = getNumericChoice();
        if (mainChoice == -1) continue;
        clearScreen();
        if (mainChoice == 1) {
            int alt = -1;
            while (true) {
                cout << CYAN << "=============================" << endl;
                cout << "                              " << endl;
                cout << YELLOW << "         Login as            " << endl;
                cout << "                              " << endl;
                cout << WHITE << "         1) Admin            " << endl;
                cout << "         2) User             " << endl;
                cout << RED << "         3) Exit             " << endl;
                cout << "                              " << endl;
                cout << CYAN << "=============================" << RESET << endl;


                cout << "Secim: ";
                alt = getNumericChoice();
                if (alt == -1) continue;

                if (alt == 1) {
                    string auser, apass;
                    cout << "Admin: "; cin >> auser;
                    cout << "Sifre: "; cin >> apass;
                    User* u = manager.login(auser, apass);
                    if (u != nullptr && u->role == "admin") {
                        cout << BOLD << GREEN << "Admin girisi ugurludur.\n" << RESET;
                        adminMenu(manager);
                    }
                    else if (auser == "admin" && apass == "adminpass") {
                        cout << BOLD << GREEN << "Admin girisi ugurludur.\n" << RESET;
                        adminMenu(manager);
                    }
                    else {
                        cout << BOLD << RED << "Yanlis admin melumatlari.\n" << RESET;
                    }
                }
                else if (alt == 2) {
                    string uname, upass;
                    cout << "Istifadeci adi: "; cin >> uname;
                    cout << "Sifre: "; cin >> upass;
                    User* u = manager.login(uname, upass);
                    if (u != nullptr && u->role == "user") {
                        cout << GREEN << "Istifadeci girisi ugurludur.\n" << RESET;
                        userMenu(manager);
                    }
                    else {
                        cout << RED << "Istifadeci adi ve ya sifre yanlis.\n" << RESET;
                    }
                }
                else if (alt == 0) break;
                else cout << "Yanlis secim.\n";
            }
        }
        else if (mainChoice == 2) {
            string newu, newp;
            do {
                cout << "Yeni istifadeci adi: ";
                getline(cin >> ws, newu);
                if (!isValidName(newu)) cout << BOLD << RED << "Xeta: Istifadeci adi yalniz herflerden ibaret olmalidir.\n" << RESET;
            } while (!isValidName(newu));
            cout << "Yeni sifre: ";
            getline(cin >> ws, newp);
            if (manager.registerUser(newu, newp)) cout << "Qeydiyyat ugurlu. Artiq daxil ola bilersiniz.\n";
            else cout << "Bu ad artiq movcuddur.\n";
        }
        else if (mainChoice == 0) {
            cout << "Proqram sonlandirildi!\n";
            break;
        }
        else cout << "Yanlis secim.\n";
    }

    return 0;
}
