#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#include <conio.h>
#include <io.h>
#include <fcntl.h>
#endif

using namespace std;

static vector<double> parse_numbers_from_string(string input) {
    for (char &ch : input) {
        if (!(isdigit(static_cast<unsigned char>(ch)) || ch == '-' || ch == '.')) {
            ch = ' ';
        }
    }
    stringstream ss(input);
    vector<double> values;
    double x = 0.0;
    while (ss >> x) {
        values.push_back(x);
    }
    return values;
}

static double clamp_value(double v, double lo, double hi) {
    return max(lo, min(hi, v));
}

struct Result {
    double effective_percent;
    double potential_percent;
    long long savings;
    string system;
    string risk_level;
};

static Result compute_result(double nominal,
                             double profit,
                             double expense_share,
                             double investment_coeff,
                             double audit_risk) {
    nominal = clamp_value(nominal, 0.1, 0.5);
    profit = clamp_value(profit, 100000.0, 100000000.0);
    expense_share = clamp_value(expense_share, 0.1, 1.0);
    investment_coeff = clamp_value(investment_coeff, 0.1, 1.0);
    audit_risk = clamp_value(audit_risk, 0.1, 1.0);

    const double eff_exp_coeff = 72.0 / 355.0;
    const double eff_risk_coeff = 17.0 / 213.0;
    double effective_rate =
        nominal * (1.0 - eff_exp_coeff * (expense_share + investment_coeff) + eff_risk_coeff * audit_risk);
    effective_rate = clamp_value(effective_rate, 0.05, nominal);

    const double pot_exp_coeff = 103.0 / 800.0;
    const double pot_inv_coeff = 39.0 / 400.0;
    const double pot_risk_coeff = 1.0 / 50.0;
    double potential_rate =
        pot_exp_coeff * (1.0 - expense_share) + pot_inv_coeff * (1.0 - investment_coeff) - pot_risk_coeff * audit_risk;
    potential_rate = clamp_value(potential_rate, 0.0, nominal);

    double min_possible = nominal - potential_rate;
    if (min_possible > effective_rate) {
        min_possible = effective_rate;
    }

    double potential_percent = (nominal - min_possible) * 100.0;

    string system;
    if (profit <= 2500000.0 && expense_share < 0.5) {
        system = "патент";
    } else if (expense_share >= 0.5 || investment_coeff >= 0.6) {
        system = "УСН";
    } else {
        system = "ОСН";
    }

    string risk_level;
    if (audit_risk < 0.4) {
        risk_level = "низкие";
    } else if (audit_risk <= 0.7) {
        risk_level = "умеренные";
    } else {
        risk_level = "высокие";
    }

    auto round1 = [](double v) { return round(v * 10.0) / 10.0; };
    Result res{};
    res.effective_percent = round1(effective_rate * 100.0);
    res.potential_percent = round1(potential_percent);
    res.savings = llround(profit * (res.potential_percent / 100.0));
    res.system = system;
    res.risk_level = risk_level;
    return res;
}

static void print_result(const Result &res) {
    cout << fixed << setprecision(1);
    cout << "Эффективная ставка: " << res.effective_percent << "%\n";
    cout << "Потенциал оптимизации: " << res.potential_percent << "%\n";
    cout << "Рекомендуемая система: " << res.system << "\n";
    cout << "Экономия: " << res.savings << " руб.\n";
    cout << "Риски: " << res.risk_level << "\n";
    cout.flush();
}

static bool read_input_values(double &nominal,
                              double &profit,
                              double &expense_share,
                              double &investment_coeff,
                              double &audit_risk) {
    cout << "Введите 5 чисел: номинальная_нагрузка, годовая_прибыль, доля_расходов, "
            "коэф_инвестиций, риск_проверок\n";
    cout.flush();

    vector<double> vals;
    while (true) {
        string line;
        if (!getline(cin, line)) {
            return false;
        }
        if (line.empty()) {
            continue;
        }
        vals = parse_numbers_from_string(line);
        if (vals.size() >= 5) {
            break;
        }
        cout << "Ошибка исходных данных, повторите ввод.\n";
        cout.flush();
    }

    nominal = vals[0];
    profit = vals[1];
    expense_share = vals[2];
    investment_coeff = vals[3];
    audit_risk = vals[4];
    return true;
}

static int show_menu() {
    cout << "\nГлавное меню:\n";
    cout << "1. Выполнение\n";
    cout << "2. Тестирование\n";
    cout << "3. Выход\n";
    cout << "Выберите пункт: ";
    cout.flush();

    string line;
    if (!getline(cin, line)) {
        return 3;
    }
    if (line.empty()) {
        return 0;
    }
    auto vals = parse_numbers_from_string(line);
    if (vals.empty()) {
        return 0;
    }
    int choice = static_cast<int>(vals[0]);
    if (choice < 1 || choice > 3) {
        return 0;
    }
    return choice;
}

static void run_execution() {
    double nominal = 0.0;
    double profit = 0.0;
    double expense_share = 0.0;
    double investment_coeff = 0.0;
    double audit_risk = 0.0;
    if (!read_input_values(nominal, profit, expense_share, investment_coeff, audit_risk)) {
        return;
    }
    Result res = compute_result(nominal, profit, expense_share, investment_coeff, audit_risk);
    print_result(res);
}

struct TestCase {
    double nominal;
    double profit;
    double expense_share;
    double investment_coeff;
    double audit_risk;
    double expected_effective;
    double expected_potential;
    long long expected_savings;
    string expected_system;
    string expected_risk;
};

static bool approx_equal(double a, double b, double eps) {
    return fabs(a - b) <= eps;
}

static void run_tests() {
    const vector<TestCase> tests = {
        {0.2, 1000000.0, 0.3, 0.2, 0.3, 18.5, 16.2, 162000, "патент", "низкие"},
        {0.35, 5000000.0, 0.6, 0.5, 0.5, 28.6, 9.0, 450000, "УСН", "умеренные"},
        {0.5, 20000000.0, 0.4, 0.7, 0.8, 42.0, 9.1, 1820000, "УСН", "высокие"},
    };

    int passed = 0;
    for (size_t i = 0; i < tests.size(); ++i) {
        const TestCase &tc = tests[i];
        Result res = compute_result(tc.nominal,
                                    tc.profit,
                                    tc.expense_share,
                                    tc.investment_coeff,
                                    tc.audit_risk);

        bool ok = approx_equal(res.effective_percent, tc.expected_effective, 0.05) &&
                  approx_equal(res.potential_percent, tc.expected_potential, 0.05) &&
                  llabs(res.savings - tc.expected_savings) <= 1 &&
                  res.system == tc.expected_system &&
                  res.risk_level == tc.expected_risk;

        cout << "Тест " << (i + 1) << ": " << (ok ? "OK" : "FAIL") << "\n";
        if (!ok) {
            cout << "Ожидалось: ставка " << tc.expected_effective << "%, потенциал " << tc.expected_potential
                 << "%, система " << tc.expected_system << ", экономия " << tc.expected_savings << " руб., риски "
                 << tc.expected_risk << "\n";
            cout << "Фактически: ставка " << res.effective_percent << "%, потенциал " << res.potential_percent
                 << "%, система " << res.system << ", экономия " << res.savings << " руб., риски " << res.risk_level
                 << "\n";
        } else {
            ++passed;
        }
    }
    cout << "Пройдено тестов: " << passed << " из " << tests.size() << "\n";
    cout.flush();
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    while (true) {
        int choice = show_menu();
        if (choice == 1) {
            run_execution();
        } else if (choice == 2) {
            run_tests();
        } else if (choice == 3) {
            break;
        } else {
            cout << "Неверный пункт меню, повторите ввод.\n";
            cout.flush();
        }
    }

#ifdef _WIN32
    if (_isatty(_fileno(stdin))) {
        cout << "Нажмите любую клавишу для выхода..." << "\n";
        cout.flush();
        _getch();
    }
#endif

    return 0;
}
