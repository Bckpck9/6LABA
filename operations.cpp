#include "operations.h"
#include <limits>//для numeric_limits
#include <algorithm>//для all_of
#include <cctype>//для isdigit

static void flushLine() {//очистка буфера ввода после cin>>
    cin.ignore(numeric_limits<streamsize>::max(), '\n');//игнорируем всё до конца строки
}

void showMenu() {//печатает меню программы
    cout << "\n" << string(40, '=') << "\n";//разделитель
    cout << " СИСТЕМА БРОНИРОВАНИЯ ОТЕЛЯ \n";//заголовок
    cout << "1.  Все типы номеров\n";//SELECT room_types
    cout << "2.  Все номера\n";//SELECT rooms + JOIN room_types
    cout << "3.  Все гости\n";//SELECT guests
    cout << "4.  Все бронирования\n";//SELECT bookings + JOIN
    cout << "5.  Все платежи\n";//SELECT payments

    cout << "\n ПОИСК \n";//блок поиска
    cout << "6.  Поиск брони по фамилии гостя\n";//WHERE ILIKE
    cout << "7.  Номера конкретного типа\n";//WHERE ILIKE

    cout << "\n ОПЕРАЦИИ \n";//CRUD операции
    cout << "8.  Зарегистрировать нового гостя\n";//INSERT guests
    cout << "9.  Оплатить бронь (статус + платеж)\n";//UPDATE bookings + INSERT payments
    cout << "10. Отменить бронирование (Удаление)\n";//DELETE bookings

    cout << "\n АНАЛИТИКА \n";//агрегации/подзапросы
    cout << "11. Загруженные номера (>1 брони)\n";//GROUP BY + HAVING
    cout << "12. Самая дорогая бронь\n";//MAX + подзапрос
    cout << "13. Количество номеров по типам\n";//LEFT JOIN + COUNT
    cout << "14. Общая статистика\n";//COUNT/AVG/SUM + COALESCE

    cout << "\n БЕЗОПАСНОСТЬ (safe demo) \n";//демо безопасного подхода
    cout << "15. Безопасный поиск гостя по имени\n";//params + ILIKE
    cout << "16. Безопасный поиск брони по ID\n";//демо: печать уязвимого SQL + блокировка нечисла
    cout << "17. Безопасное удаление броней по телефону\n";//params + подтверждение

    cout << "\n0.  Выход\n";//завершение
}

void viewAllRoomTypes(pqxx::work& txn) {//показать все типы номеров
    cout << "\n--- Типы номеров ---\n";//шапка
    pqxx::result res = txn.exec(//выполнить SELECT
        "SELECT room_type_id, type_name, price_per_night, max_guests "
        "FROM room_types ORDER BY room_type_id"
    );

    if (res.empty()) {//если строк нет
        cout << "Типов номеров нет.\n";//сообщение
        return;//выход
    }

    for (const auto& row : res) {//перебор строк результата
        cout << "[" << row["room_type_id"].as<int>() << "] "//room_type_id
             << row["type_name"].c_str()//название типа
             << " | " << row["price_per_night"].as<double>() << " руб/ночь"//цена
             << " | макс. гостей: " << row["max_guests"].as<int>()//лимит гостей
             << "\n";
    }
}

void viewAllRooms(pqxx::work& txn) {//показать все номера + типы
    cout << "\n--- Номера ---\n";//шапка
    pqxx::result res = txn.exec(//JOIN rooms + room_types
        "SELECT r.room_id, r.room_number, rt.type_name, rt.price_per_night "
        "FROM rooms r "
        "JOIN room_types rt ON rt.room_type_id = r.room_type_id "//соединение по room_type_id
        "ORDER BY r.room_number"
    );

    if (res.empty()) {//если нет комнат
        cout << "Номеров нет.\n";
        return;
    }

    for (const auto& row : res) {//перебор строк
        cout << "[" << row["room_id"].as<int>() << "] "//id комнаты
             << row["room_number"].c_str()//номер (101,102...)
             << " | " << row["type_name"].c_str()//тип
             << " | " << row["price_per_night"].as<double>() << " руб/ночь\n";//цена
    }
}

void viewAllGuests(pqxx::work& txn) {//показать всех гостей
    cout << "\n--- Гости ---\n";//шапка
    pqxx::result res = txn.exec(//SELECT guests
        "SELECT guest_id, first_name, last_name, phone, email "
        "FROM guests ORDER BY guest_id"
    );

    if (res.empty()) {//если гостей нет
        cout << "Гостей нет.\n";
        return;
    }

    for (const auto& row : res) {//перебор строк
        cout << "[" << row["guest_id"].as<int>() << "] "//id гостя
             << row["first_name"].c_str() << " " << row["last_name"].c_str()//ФИ
             << " | phone: " << (row["phone"].is_null() ? "-" : row["phone"].c_str())//телефон или "-"
             << " | email: " << (row["email"].is_null() ? "-" : row["email"].c_str())//почта или "-"
             << "\n";
    }
}

void viewAllBookings(pqxx::work& txn) {//показать все бронирования с JOIN
    cout << "\n--- Бронирования ---\n";//шапка
    pqxx::result res = txn.exec(//JOIN bookings+guests+rooms+room_types
        "SELECT b.booking_id, b.check_in_date, b.check_out_date, b.num_guests, b.paid, b.total_price, "
        "g.first_name || ' ' || g.last_name AS guest_name, "
        "r.room_number AS room_num, rt.type_name AS room_type "
        "FROM bookings b "
        "JOIN guests g ON g.guest_id = b.guest_id "//связь брони с гостем
        "JOIN rooms r ON r.room_id = b.room_id "//связь брони с номером
        "JOIN room_types rt ON rt.room_type_id = r.room_type_id "//связь номера с типом
        "ORDER BY b.check_in_date, b.booking_id"
    );

    if (res.empty()) {//если броней нет
        cout << "Бронирований нет.\n";
        return;
    }

    for (const auto& row : res) {//перебор строк
        cout << "[" << row["booking_id"].as<int>() << "] "//id брони
             << row["guest_name"].c_str()//ФИО гостя
             << " | номер " << row["room_num"].c_str()//номер комнаты
             << " (" << row["room_type"].c_str() << ")"//тип номера
             << " | " << row["check_in_date"].c_str() << " -> " << row["check_out_date"].c_str()//даты
             << " | гостей: " << row["num_guests"].as<int>()//кол-во гостей
             << " | " << (row["paid"].as<bool>() ? "ОПЛАЧЕНО" : "НЕ ОПЛАЧЕНО")//флаг paid
             << " | " << row["total_price"].as<double>() << " руб.\n";//стоимость
    }
}

void viewAllPayments(pqxx::work& txn) {//показать платежи
    cout << "\n--- Платежи ---\n";//шапка
    pqxx::result res = txn.exec(//SELECT payments
        "SELECT payment_id, booking_id, amount, payment_date, payment_method "
        "FROM payments ORDER BY payment_date DESC, payment_id DESC"
    );

    if (res.empty()) {//если платежей нет
        cout << "Платежей нет.\n";
        return;
    }

    for (const auto& row : res) {//перебор строк
        cout << "[" << row["payment_id"].as<int>() << "] "//id платежа
             << "бронь #" << row["booking_id"].as<int>()//id брони
             << " | " << row["amount"].as<double>() << " руб."//сумма
             << " | " << row["payment_date"].c_str()//дата
             << " | " << row["payment_method"].c_str()//метод
             << "\n";
    }
}

void searchBookingsByLastName(pqxx::work& txn) {//поиск броней по фамилии
    string lastName;//ввод пользователя
    cout << "Введите фамилию (или часть): ";
    getline(cin, lastName);//считываем строку целиком

    pqxx::result res = txn.exec(//параметризованный поиск (защита от инъекций)
        "SELECT b.booking_id, g.first_name || ' ' || g.last_name AS guest, r.room_number "
        "FROM bookings b "
        "JOIN guests g ON g.guest_id = b.guest_id "
        "JOIN rooms r ON r.room_id = b.room_id "
        "WHERE g.last_name ILIKE '%' || $1 || '%' "
        "ORDER BY b.booking_id",
        pqxx::params{lastName}//$1 = lastName
    );

    if (res.empty()) {//если ничего не найдено
        cout << "Брони не найдены.\n";
        return;
    }

    for (const auto& row : res) {//перебор результатов
        cout << "Бронь #" << row["booking_id"].as<int>()//id брони
             << " | " << row["guest"].c_str()//ФИО
             << " | номер: " << row["room_number"].c_str() << "\n";//комната
    }
}

void searchRoomsByType(pqxx::work& txn) {//поиск комнат по типу
    string typeName;//ввод пользователя
    cout << "Введите тип номера (или часть): ";
    getline(cin, typeName);//читаем строку

    pqxx::result res = txn.exec(//JOIN + ILIKE с параметром
        "SELECT r.room_number, rt.type_name, rt.price_per_night "
        "FROM rooms r "
        "JOIN room_types rt ON rt.room_type_id = r.room_type_id "
        "WHERE rt.type_name ILIKE '%' || $1 || '%' "
        "ORDER BY r.room_number",
        pqxx::params{typeName}//$1 = typeName
    );

    if (res.empty()) {//если нет совпадений
        cout << "Номера не найдены.\n";
        return;
    }

    for (const auto& row : res) {//вывод результатов
        cout << "Номер: " << row["room_number"].c_str()//номер комнаты
             << " | тип: " << row["type_name"].c_str()//тип
             << " | " << row["price_per_night"].as<double>() << " руб/ночь\n";//цена
    }
}

void registerNewGuest(pqxx::work& txn) {//добавление гостя (INSERT)
    string first_name, last_name, phone, email;//поля гостя

    cout << "Имя: ";
    getline(cin, first_name);//имя
    cout << "Фамилия: ";
    getline(cin, last_name);//фамилия
    cout << "Телефон (можно пусто): ";
    getline(cin, phone);//телефон
    cout << "Email (можно пусто): ";
    getline(cin, email);//почта

    try {//ловим ошибки БД (например, ограничения)
        txn.exec(//INSERT с NULLIF для пустых строк
            "INSERT INTO guests (first_name, last_name, phone, email) "
            "VALUES ($1, $2, NULLIF($3, ''), NULLIF($4, ''))",
            pqxx::params{first_name, last_name, phone, email}//параметры вместо конкатенации
        );
        cout << "Гость добавлен.\n";
    } catch (const exception& e) {//ошибка SQL/БД
        cout << "Не удалось добавить гостя: " << e.what() << "\n";
    }
}

void updateBookingPaymentStatus(pqxx::work& txn) {//оплата брони: обновление + создание платежа
    int bookingId;//ID брони
    cout << "ID брони: ";
    if (!(cin >> bookingId)) {//проверка ввода числа
        cout << "Ошибка: нужно число.\n";
        cin.clear();//сброс состояния потока
        flushLine();//очистка строки
        return;
    }
    flushLine();//убираем \n после числа

    pqxx::result bres = txn.exec(//проверяем бронь и берём paid+total_price
        "SELECT booking_id, paid, total_price FROM bookings WHERE booking_id = $1",
        pqxx::params{bookingId}
    );

    if (bres.empty()) {//бронь не найдена
        cout << "Бронь не найдена.\n";
        return;
    }

    bool alreadyPaid = bres[0]["paid"].as<bool>();//текущий статус оплаты
    double total = bres[0]["total_price"].as<double>();//стоимость брони

    if (!alreadyPaid) {//если ещё не оплачено
        txn.exec(//ставим paid=true
            "UPDATE bookings SET paid = TRUE WHERE booking_id = $1",
            pqxx::params{bookingId}
        );
        cout << "Статус брони обновлён: ОПЛАЧЕНО.\n";
    } else {//если уже оплачено
        cout << "Бронь уже была оплачена.\n";
    }

    pqxx::result pres = txn.exec(//проверяем, есть ли уже платеж
        "SELECT 1 FROM payments WHERE booking_id = $1 LIMIT 1",
        pqxx::params{bookingId}
    );
    if (!pres.empty()) {//если платеж найден
        cout << "Платёж уже существует.\n";
        return;
    }

    string method;//метод оплаты
    cout << "Способ оплаты (card/cash/transfer): ";
    getline(cin, method);//читаем строку
    if (method.empty()) method = "card";//дефолтное значение

    txn.exec(//создаем платеж на всю сумму брони
        "INSERT INTO payments (booking_id, amount, payment_method) VALUES ($1, $2, $3)",
        pqxx::params{bookingId, total, method}
    );

    cout << "Платёж создан на сумму " << total << " руб.\n";
}

void cancelBooking(pqxx::work& txn) {//удаление брони
    int bookingId;//ID брони
    cout << "Введите ID брони для отмены: ";
    if (!(cin >> bookingId)) {//проверяем, что число
        cout << "Ошибка: нужно число.\n";
        cin.clear();//сброс ошибки ввода
        flushLine();//очистка
        return;
    }
    flushLine();//съедаем \n

    pqxx::result res = txn.exec(//DELETE по id
        "DELETE FROM bookings WHERE booking_id = $1",
        pqxx::params{bookingId}
    );

    cout << "Удалено бронирований: " << res.affected_rows() << "\n";//сколько строк удалили
}

void showRoomsStats(pqxx::work& txn) {//номера с бронированиями > 1
    cout << "\n--- Загруженные номера (>1 брони) ---\n";
    pqxx::result res = txn.exec(//GROUP BY + HAVING
        "SELECT r.room_number, COUNT(b.booking_id) AS bookings_count "
        "FROM rooms r "
        "JOIN bookings b ON b.room_id = r.room_id "
        "GROUP BY r.room_number "
        "HAVING COUNT(b.booking_id) > 1 "
        "ORDER BY bookings_count DESC"
    );

    if (res.empty()) {//нет таких номеров
        cout << "Нет номеров с количеством броней > 1.\n";
        return;
    }

    for (const auto& row : res) {//вывод
        cout << row["room_number"].c_str()
             << ": " << row["bookings_count"].as<int>() << " бронирований\n";
    }
}

void showMostExpensiveBooking(pqxx::work& txn) {//самая дорогая бронь
    cout << "\n--- Самая дорогая бронь ---\n";
    pqxx::result res = txn.exec(//подзапрос с MAX
        "SELECT booking_id, total_price FROM bookings "
        "WHERE total_price = (SELECT MAX(total_price) FROM bookings)"
    );

    if (res.empty()) {//если броней нет
        cout << "Бронирований нет.\n";
        return;
    }

    for (const auto& row : res) {//вывод (может быть несколько броней с одинаковым max)
        cout << "Бронь #" << row["booking_id"].as<int>()
             << " стоит " << row["total_price"].as<double>() << " руб.\n";
    }
}

void showRoomTypesCount(pqxx::work& txn) {//кол-во номеров по типам
    cout << "\n--- Количество номеров по типам ---\n";
    pqxx::result res = txn.exec(//LEFT JOIN чтобы показать типы даже без номеров
        "SELECT rt.type_name, COUNT(r.room_id) AS room_count "
        "FROM room_types rt "
        "LEFT JOIN rooms r ON r.room_type_id = rt.room_type_id "
        "GROUP BY rt.type_name "
        "ORDER BY rt.type_name"
    );

    for (const auto& row : res) {//вывод
        cout << row["type_name"].c_str()
             << ": " << row["room_count"].as<int>() << " номеров\n";
    }
}

void showGeneralStats(pqxx::work& txn) {//общая статистика по БД
    cout << "\n--- Общая статистика ---\n";
    pqxx::result res = txn.exec(//скалярные подзапросы + COALESCE
        "SELECT "
        "(SELECT COUNT(*) FROM bookings) AS total_bookings, "
        "(SELECT COUNT(*) FROM guests) AS total_guests, "
        "(SELECT COALESCE(ROUND(AVG(total_price)::numeric, 2), 0) FROM bookings) AS avg_price, "
        "(SELECT COALESCE(ROUND(SUM(amount)::numeric, 2), 0) FROM payments) AS total_paid_sum"
    );

    cout << "Всего бронирований: " << res[0]["total_bookings"].as<long>() << "\n";
    cout << "Всего гостей:       " << res[0]["total_guests"].as<long>() << "\n";
    cout << "Средняя цена брони: " << res[0]["avg_price"].c_str() << "\n";
    cout << "Сумма платежей:     " << res[0]["total_paid_sum"].c_str() << "\n";
}

/* ======= ДЕМО (безопасные) ======= */

void demoVulnerableSearch(pqxx::work& txn) {//безопасный поиск по имени (параметры)
    string namePart;//ввод пользователя
    cout << "Введите имя гостя (или часть): ";
    getline(cin, namePart);//считываем строку

    pqxx::result res = txn.exec(//ILIKE + параметр $1
        "SELECT guest_id, first_name, last_name FROM guests "
        "WHERE first_name ILIKE '%' || $1 || '%' "
        "ORDER BY guest_id",
        pqxx::params{namePart}
    );

    if (res.empty()) {//не найдено
        cout << "Совпадений нет.\n";
        return;
    }

    for (const auto& row : res) {//вывод
        cout << "[" << row["guest_id"].as<int>() << "] "
             << row["first_name"].c_str() << " " << row["last_name"].c_str() << "\n";
    }
}

void demoUnionInjection(pqxx::work& txn) {//DEMO: показывает уязвимый SQL, но блокирует нечисловой ввод
    string idStr;//ввод пользователя
    cout << "Введите ID брони: ";
    getline(cin, idStr);//читаем строку 

    string query =//уязвимый пример: конкатенация
        "SELECT booking_id::text, total_price::text "
        "FROM bookings "
        "WHERE booking_id = " + idStr;

    cout << "Выполняемый SQL (НЕБЕЗОПАСНЫЙ пример): " << query << "\n";//печать SQL для отчёта

    bool onlyDigits = !idStr.empty() &&//проверка: строка не пустая
                      std::all_of(idStr.begin(), idStr.end(),//проверяем каждый символ
                                  [](unsigned char c){ return std::isdigit(c); });//только цифры

    if (!onlyDigits) {//если не число
        cout << "[DEMO] Обнаружен нечисловой ввод. В реальном уязвимом коде это могло бы привести к SQL-инъекции.\n";
        cout << "[DEMO] Выполнение запроса заблокировано.\n";
        cout << "Как правильно: использовать параметризованный запрос с $1 и pqxx::params.\n";
        return;
    }

    try {//выполняем только если ввод безопасный
        pqxx::result res = txn.exec(query);//выполнение уже нормального вида WHERE booking_id=число
        if (res.empty()) {//нет брони
            cout << "Бронь не найдена.\n";
            return;
        }
        for (const auto& row : res) {//вывод
            cout << "booking_id=" << row[0].c_str() << " | total_price=" << row[1].c_str() << "\n";
        }
    } catch (const std::exception& e) {//ловим ошибки SQL
        cout << "Ошибка SQL: " << e.what() << "\n";
    }

    cout << "\n[SAFE] Пример правильного варианта (для отчёта):\n";
    cout << "txn.exec(\"SELECT booking_id::text, total_price::text FROM bookings WHERE booking_id = $1\", pqxx::params{bookingId});\n";
}

void demoVulnerableDelete(pqxx::work& txn) {//безопасное удаление броней по телефону (с подтверждением)
    string phone;//ввод телефона
    cout << "Введите телефон гостя для удаления его броней: ";
    getline(cin, phone);//читаем строку

    pqxx::result list = txn.exec(//получаем список броней по телефону
        "SELECT b.booking_id "
        "FROM bookings b "
        "JOIN guests g ON g.guest_id = b.guest_id "
        "WHERE g.phone = $1 "
        "ORDER BY b.booking_id",
        pqxx::params{phone}
    );

    if (list.empty()) {//если броней нет
        cout << "Броней по этому телефону нет (или гостя нет).\n";
        return;
    }

    cout << "Будут удалены брони: ";//предпросмотр
    for (pqxx::result::size_type i = 0; i < list.size(); ++i) {//проходим по результату
        cout << list[i]["booking_id"].as<int>() << (i + 1 < list.size() ? ", " : "");//печать через запятую
    }
    cout << "\nПодтвердить удаление? (yes/no): ";//подтверждение

    string ans;//ответ пользователя
    getline(cin, ans);//читаем ответ
    if (ans != "yes") {//если не yes, отменяем
        cout << "Отмена.\n";
        return;
    }

    pqxx::result del = txn.exec(//удаляем все брони гостя по телефону (через подзапрос)
        "DELETE FROM bookings "
        "WHERE guest_id IN (SELECT guest_id FROM guests WHERE phone = $1)",
        pqxx::params{phone}
    );

    cout << "Удалено бронирований: " << del.affected_rows() << "\n";//сколько удалили
}
