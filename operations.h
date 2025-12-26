#ifndef OPERATIONS_H
#define OPERATIONS_H

#include <iostream>
#include <string>
#include <pqxx/pqxx>

using namespace std;

void showMenu();

void viewAllRoomTypes(pqxx::work& txn);
void viewAllRooms(pqxx::work& txn);
void viewAllGuests(pqxx::work& txn);
void viewAllBookings(pqxx::work& txn);
void viewAllPayments(pqxx::work& txn);

void searchBookingsByLastName(pqxx::work& txn);
void searchRoomsByType(pqxx::work& txn);

void registerNewGuest(pqxx::work& txn);
void updateBookingPaymentStatus(pqxx::work& txn);
void cancelBooking(pqxx::work& txn);

void showRoomsStats(pqxx::work& txn);
void showMostExpensiveBooking(pqxx::work& txn);
void showRoomTypesCount(pqxx::work& txn);
void showGeneralStats(pqxx::work& txn);

void demoVulnerableSearch(pqxx::work& txn);
void demoUnionInjection(pqxx::work& txn);
void demoVulnerableDelete(pqxx::work& txn);

#endif
