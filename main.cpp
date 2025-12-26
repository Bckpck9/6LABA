#include "operations.h"

#include <cstdlib>
#include <iostream>
#include <limits>
#include <pqxx/pqxx>
#include <string>

using namespace std;

static void flushLine() {
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

int main() {
    try {
        // Можно задать строку подключения через переменную окружения:
        const char* env = std::getenv("DB_CONN");
        std::string connStr = env ? env
            : "host=localhost port=5432 dbname=hotel_booking user=postgres password=ssps2005";

        pqxx::connection conn(connStr);

        if (!conn.is_open()) {
            cout << "Критическая ошибка: нет подключения к БД!\n";
            return 1;
        }
        cout << "Подключение к базе данных успешно!\n";

        int choice = -1;

        while (choice != 0) {
            showMenu();
            cout << "Ваш выбор: ";

            if (!(cin >> choice)) {
                cout << "Ошибка ввода! Введите число.\n";
                cin.clear();
                flushLine();
                continue;
            }
            flushLine(); 

            try {
                pqxx::work txn(conn);

                switch (choice) {
                    case 1:  viewAllRoomTypes(txn); break;
                    case 2:  viewAllRooms(txn); break;
                    case 3:  viewAllGuests(txn); break;
                    case 4:  viewAllBookings(txn); break;
                    case 5:  viewAllPayments(txn); break;

                    case 6:  searchBookingsByLastName(txn); break;
                    case 7:  searchRoomsByType(txn); break;

                    case 8:  registerNewGuest(txn); break;
                    case 9:  updateBookingPaymentStatus(txn); break;
                    case 10: cancelBooking(txn); break;

                    case 11: showRoomsStats(txn); break;
                    case 12: showMostExpensiveBooking(txn); break;
                    case 13: showRoomTypesCount(txn); break;
                    case 14: showGeneralStats(txn); break;

                    case 15: demoVulnerableSearch(txn); break;
                    case 16: demoUnionInjection(txn); break;
                    case 17: demoVulnerableDelete(txn); break;

                    case 0:
                        cout << "Завершение работы...\n";
                        break;

                    default:
                        cout << "Неверный пункт меню.\n";
                        break;
                }

                if (choice != 0) txn.commit();

            } catch (const std::exception& e) {
                cout << "Ошибка выполнения операции: " << e.what() << "\n";
            }
        }

    } catch (const std::exception& e) {
        cerr << "Глобальная ошибка: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
