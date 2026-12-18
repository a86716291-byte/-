#pragma once
#include "Models.h"
namespace CinemaSystem {
    class DataManager {
        public:
        fs::path root="CinemaData";
        Repository<Film> films;
        Repository<Hall> halls;
        Repository<Session> sessions;
        Repository<Account> users;
        Repository<Ticket> tickets;
        Repository<Sale> sales;
        Repository<Refund> refunds;
        void load();
        void save() const;
        void seed();
        void backup() const;
        void audit(const string& message) const;
    };
    class AuthManager {
        DataManager& db;
        public:
        explicit AuthManager(DataManager& d):db(d) {
        }
        int login();
        Account inputAccount(int role,int id);
        void registerClient();
    };
    class BookingManager {
        DataManager& db;
        std::unique_ptr<IPricingStrategy> pricing=std::make_unique<StandardPricing>();
        public:
        static constexpr int reservationSeconds=900;
        explicit BookingManager(DataManager& d):db(d) {
        }
        void expire();
        SeatStatus status(int session,int row,int seat) const;
        void map(int session) const;
        int reserveSeat(int client,int session,int row,int seat);
        void confirmReservation(int cashier,int ticket,int method);
        void refundTicket(int client,int sale,const string& reason);
        void processRefundRequest(int cashier,int refund,bool approve);
        void receipt(int ticket,std::ostream& out) const;
    };
    class MenuManager {
        DataManager db;
        AuthManager auth {
            db
        };
        BookingManager booking {
            db
        };
        void admin(int id);
        void cashier(int id);
        void client(int id);
        void films();
        void halls();
        void sessions();
        void users(int id);
        void schedule(bool futureOnly);
        void report(int cashier=0);
        void requests(int id);
        void refundRequests(int id);
        void listUsers(bool clientsOnly=false);
        public:
        void run();
    };
}
