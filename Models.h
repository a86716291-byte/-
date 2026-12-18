#pragma once
#include "Core.h"
namespace CinemaSystem {
    enum class UserRole {
        CLIENT, CASHIER, ADMINISTRATOR
    };
    enum class SeatCategory {
        STANDARD, COMFORT, VIP, ACCESSIBLE
    };
    enum class SeatStatus {
        FREE, RESERVED, SOLD, UNAVAILABLE
    };
    enum class ClientType {
        REGULAR, STUDENT, PENSIONER, CHILD, VIP
    };
    enum class PaymentMethod {
        CASH, CARD, ONLINE
    };
    class Film {
        public:
        int id=0;
        string title,genre,director;
        int duration=90,age=0,year=2026;
        double rating=0;
        friend std::ostream& operator<<(std::ostream&,const Film&);
        friend std::istream& operator>>(std::istream&,Film&);
        bool operator<(const Film& other) const {
            return title<other.title;
        }
    };
    struct Hall {
        int id=0;
        string name;
        int rows=1,seats=1;
        int capacity() const {
            return rows*seats;
        }
        SeatCategory category(int row,int seat) const;
    };
    struct Session {
        int id=0,film=0,hall=0;
        long long start=0;
        double price=0;
    };
    struct Account {
        int id=0;
        string login,salt,hash,name,phone,email;
        int role=0,age=18,type=0;
        double salary=0;
        int failures=0;
        long long locked=0;
    };
    class Person {
        protected:
        Account data;
        public:
        static inline int totalCreatedPersons=0;
        explicit Person(Account a):data(std::move(a)) {
            ++totalCreatedPersons;
        }
        virtual ~Person()=default;
        virtual string roleName() const=0;
        int id()const {
            return data.id;
        }
        const string& name()const {
            return data.name;
        }
        static std::unique_ptr<Person> create(const Account& a);
    };
    class Client:public Person {
        public:using Person::Person;
        string roleName()const override {
            return "Клиент";
        }
    };
    class Employee:public Person {
        public:using Person::Person;
        string roleName()const override {
            return data.role==1?"Кассир":"Администратор";
        }
    };
    class CinemaDocument {
        protected:
        int documentId=0;
        long long createdAt=0;
        public:
        virtual ~CinemaDocument()=default;
        virtual string getDocumentType() const=0;
        virtual void display(std::ostream& out) const=0;
    };
    class Ticket:public CinemaDocument {
        public:
        int id=0,session=0,client=0,row=0,seat=0,status=0;
        long long created=0;
        double price=0;
        string getDocumentType()const override {
            return "Билет";
        }
        void display(std::ostream& out)const override;
    };
    class FinancialOperation:public CinemaDocument {
        public:
        int id=0;
        double amount=0;
        long long created=0;
        virtual double getCashFlowDelta()const=0;
        virtual double calculateFinalAmount()const {
            return amount;
        }
    };
    class Sale:public FinancialOperation {
        public:
        int ticket=0,cashier=0,method=0,refunded=0;
        string getDocumentType()const override {
            return "Продажа";
        }
        double getCashFlowDelta()const override {
            return amount;
        }
        void display(std::ostream& out)const override;
    };
    class Refund:public FinancialOperation {
        public:
        int sale=0,cashier=0,status=0;
        string reason;
        string getDocumentType()const override {
            return "Возврат";
        }
        double getCashFlowDelta()const override {
            return status==1?-amount:0;
        }
        void display(std::ostream& out)const override;
    };
#define STREAMS(T) std::ostream& operator<<(std::ostream&,const T&); std::istream& operator>>(std::istream&,T&);
    STREAMS(Film) STREAMS(Hall) STREAMS(Session) STREAMS(Account) STREAMS(Ticket) STREAMS(Sale) STREAMS(Refund)
#undef STREAMS
    class IPricingStrategy {
        public:virtual ~IPricingStrategy()=default;
        virtual double calculate(double base,SeatCategory cat,long long start,ClientType type)const=0;
    };
    class StandardPricing:public IPricingStrategy {
        public:double calculate(double base,SeatCategory cat,long long start,ClientType type)const override;
    };
    string roleName(int role);
    string ticketStatus(int status);
}
