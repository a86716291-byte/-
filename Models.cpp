#include "Models.h"
namespace CinemaSystem {
    using std::quoted;
    SeatCategory Hall::category(int row,int seat)const {
        require(row>=1&&row<=rows&&seat>=1&&seat<=seats,"Нет такого места");
        if(row==rows&&seat%4==0)return SeatCategory::ACCESSIBLE;
        if(row==1)return SeatCategory::VIP;
        if(row<=rows/3)return SeatCategory::COMFORT;
        return SeatCategory::STANDARD;
    }
    std::unique_ptr<Person> Person::create(const Account& a) {
        if(a.role==0)return std::make_unique<Client>(a);
        return std::make_unique<Employee>(a);
    }
    string roleName(int r) {
        return r==0?"Клиент":r==1?"Кассир":"Администратор";
    }
    string ticketStatus(int s) {
        return s==0?"Бронь":s==1?"Оплачен":s==2?"Истёк/отменён":"Возвращён";
    }
    void Ticket::display(std::ostream& o)const {
        o<<"TKT-"<<id<<" | сеанс "<<session<<" | ряд "<<row<<" место "<<seat<<" | "<<price<<" BYN | "<<ticketStatus(status)<<'\n';
    }
    void Sale::display(std::ostream& o)const {
        o<<"TRX-"<<id<<" | билет "<<ticket<<" | "<<amount<<" BYN\n";
    }
    void Refund::display(std::ostream& o)const {
        o<<"Возврат "<<id<<" | продажа "<<sale<<" | "<<amount<<" BYN | "<<(status==0?"Ожидает":status==1?"Одобрен":"Отклонён")<<" | "<<reason<<'\n';
    }
    std::ostream& operator<<(std::ostream& o,const Film& x) {
        return o<<x.id<<' '<<quoted(x.title)<<' '<<quoted(x.genre)<<' '<<quoted(x.director)<<' '<<x.duration<<' '<<x.age<<' '<<x.year<<' '<<x.rating;
    }
    std::istream& operator>>(std::istream& i,Film& x) {
        return i>>x.id>>quoted(x.title)>>quoted(x.genre)>>quoted(x.director)>>x.duration>>x.age>>x.year>>x.rating;
    }
    std::ostream& operator<<(std::ostream& o,const Hall& x) {
        return o<<x.id<<' '<<quoted(x.name)<<' '<<x.rows<<' '<<x.seats;
    }
    std::istream& operator>>(std::istream& i,Hall& x) {
        return i>>x.id>>quoted(x.name)>>x.rows>>x.seats;
    }
    std::ostream& operator<<(std::ostream& o,const Session& x) {
        return o<<x.id<<' '<<x.film<<' '<<x.hall<<' '<<x.start<<' '<<x.price;
    }
    std::istream& operator>>(std::istream& i,Session& x) {
        return i>>x.id>>x.film>>x.hall>>x.start>>x.price;
    }
    std::ostream& operator<<(std::ostream& o,const Account& x) {
        return o<<x.id<<' '<<quoted(x.login)<<' '<<quoted(x.salt)<<' '<<quoted(x.hash)<<' '<<quoted(x.name)<<' '<<quoted(x.phone)<<' '<<quoted(x.email)<<' '<<x.role<<' '<<x.age<<' '<<x.type<<' '<<x.salary<<' '<<x.failures<<' '<<x.locked;
    }
    std::istream& operator>>(std::istream& i,Account& x) {
        return i>>x.id>>quoted(x.login)>>quoted(x.salt)>>quoted(x.hash)>>quoted(x.name)>>quoted(x.phone)>>quoted(x.email)>>x.role>>x.age>>x.type>>x.salary>>x.failures>>x.locked;
    }
    std::ostream& operator<<(std::ostream& o,const Ticket& x) {
        return o<<x.id<<' '<<x.session<<' '<<x.client<<' '<<x.row<<' '<<x.seat<<' '<<x.status<<' '<<x.created<<' '<<x.price;
    }
    std::istream& operator>>(std::istream& i,Ticket& x) {
        return i>>x.id>>x.session>>x.client>>x.row>>x.seat>>x.status>>x.created>>x.price;
    }
    std::ostream& operator<<(std::ostream& o,const Sale& x) {
        return o<<x.id<<' '<<x.ticket<<' '<<x.cashier<<' '<<x.method<<' '<<x.refunded<<' '<<x.created<<' '<<x.amount;
    }
    std::istream& operator>>(std::istream& i,Sale& x) {
        return i>>x.id>>x.ticket>>x.cashier>>x.method>>x.refunded>>x.created>>x.amount;
    }
    std::ostream& operator<<(std::ostream& o,const Refund& x) {
        return o<<x.id<<' '<<x.sale<<' '<<x.cashier<<' '<<x.status<<' '<<x.created<<' '<<x.amount<<' '<<quoted(x.reason);
    }
    std::istream& operator>>(std::istream& i,Refund& x) {
        return i>>x.id>>x.sale>>x.cashier>>x.status>>x.created>>x.amount>>quoted(x.reason);
    }
    double StandardPricing::calculate(double base,SeatCategory cat,long long start,ClientType type)const {
        const double seats[]= {
            1,1.4,1.8,.8
        }, discounts[]= {
            1,.8,.7,.5,.85
        };
        auto t=local(start);
        double time=t.tm_hour<12?.8:t.tm_hour<17?1:t.tm_hour<21?1.1:1.2;
        double day=t.tm_wday==0||t.tm_wday>=5?1.1:.9;
        return money(base*seats[static_cast<int>(cat)]*discounts[static_cast<int>(type)]*time*day);
    }
}
