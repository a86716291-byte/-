#include "Cinema.h"
namespace CinemaSystem {
    void BookingManager::expire() {
        bool changed=false;
        for(auto& t:db.tickets.all())if(t->status==0&&(now()-t->created>=reservationSeconds||db.sessions.get(t->session).start<=now())) {
            t->status=2;
            changed=true;
        }
        if(changed)db.save();
    }
    SeatStatus BookingManager::status(int session,int row,int seat)const {
        auto& s=db.sessions.get(session);
        db.halls.get(s.hall).category(row,seat);
        for(auto& t:db.tickets.all())if(t->session==session&&t->row==row&&t->seat==seat) {
            if(t->status==1)return SeatStatus::SOLD;
            if(t->status==0&&now()-t->created<reservationSeconds&&s.start>now())return SeatStatus::RESERVED;
        }
        return SeatStatus::FREE;
    }
    void BookingManager::map(int id)const {
        auto& s=db.sessions.get(id);
        auto& h=db.halls.get(s.hall);
        std::cout<<h.name<<" | "<<db.films.get(s.film).title<<" | "<<date(s.start)<<"\nЭКРАН\n    ";
        for(int c=1;c<=h.seats;++c)std::cout<<std::setw(3)<<c;
        std::cout<<'\n';
        const char categories[]= {
            'S','C','V','A'
        };
        for(int r=1;r<=h.rows;++r) {
            std::cout<<std::setw(3)<<r<<' ';
            for(int c=1;c<=h.seats;++c) {
                auto st=status(id,r,c);
                char ch=st==SeatStatus::SOLD?'X':st==SeatStatus::RESERVED?'R':categories[static_cast<int>(h.category(r,c))];
                std::cout<<std::setw(3)<<ch;
            }
            std::cout<<'\n';
        }
        std::cout<<"S - стандарт, C - комфорт, V - VIP, A - ОВЗ, R - бронь, X - продано\n";
    }
    int BookingManager::reserveSeat(int client,int session,int row,int seat) {
        expire();
        auto& a=db.users.get(client);
        auto& s=db.sessions.get(session);
        auto& f=db.films.get(s.film);
        auto& h=db.halls.get(s.hall);
        require(a.role==0,"Бронирование доступно клиенту");
        require(s.start>now(),"Сеанс уже начался");
        if(a.age<f.age)throw BookingException("Возрастное ограничение");
        if(status(session,row,seat)!=SeatStatus::FREE)throw BookingException("Место занято");
        Ticket t;
        t.id=db.tickets.nextId();
        t.session=session;
        t.client=client;
        t.row=row;
        t.seat=seat;
        t.created=now();
        t.price=pricing->calculate(s.price,h.category(row,seat),s.start,static_cast<ClientType>(a.type));
        db.tickets.add(t);
        db.save();
        db.audit("Бронь TKT-"+std::to_string(t.id));
        return t.id;
    }
    void BookingManager::confirmReservation(int cashier,int ticket,int method) {
        expire();
        require(db.users.get(cashier).role!=0,"Нет прав");
        require(method>=0&&method<=2,"Способ оплаты");
        auto& t=db.tickets.get(ticket);
        require(t.status==0,"Бронь недоступна");
        Sale s;
        s.id=db.sales.nextId();
        s.ticket=ticket;
        s.cashier=cashier;
        s.method=method;
        s.created=now();
        s.amount=money(t.price*(method==2?.95:1));
        db.sales.add(s);
        t.status=1;
        t.price=s.amount;
        db.save();
        db.audit("Продажа TRX-"+std::to_string(s.id));
        receipt(ticket,std::cout);
        std::ofstream out(db.root/("receipt_"+std::to_string(ticket)+".txt"));
        receipt(ticket,out);
        out.close();
        if(!out)throw FileException("Не сохранён чек");
    }
    void BookingManager::receipt(int ticket,std::ostream& out)const {
        auto& t=db.tickets.get(ticket);
        auto& s=db.sessions.get(t.session);
        out<<"КИНОТЕАТР — БИЛЕТ\n"<<db.films.get(s.film).title<<'\n'<<db.halls.get(s.hall).name<<" | "<<date(s.start)<<'\n';
        t.display(out);
    }
    void BookingManager::refundTicket(int client,int sale,const string& reason) {
        auto& s=db.sales.get(sale);
        auto& t=db.tickets.get(s.ticket);
        require(t.client==client,"Чужой билет");
        require(t.status==1&&!s.refunded,"Билет не подлежит возврату");
        for(auto& r:db.refunds.all())require(r->sale!=sale||r->status!=0,"Заявка уже существует");
        auto seconds=db.sessions.get(t.session).start-now();
        if(seconds<=3600)throw BookingException("До сеанса не более часа");
        Refund r;
        r.id=db.refunds.nextId();
        r.sale=sale;
        r.created=now();
        r.amount=money(s.amount*(seconds>10800?.8:.5));
        r.reason=reason;
        db.refunds.add(r);
        db.save();
        db.audit("Заявка на возврат");
        r.display(std::cout);
    }
    void BookingManager::processRefundRequest(int cashier,int refund,bool approve) {
        require(db.users.get(cashier).role!=0,"Нет прав");
        auto& r=db.refunds.get(refund);
        require(r.status==0,"Заявка уже обработана");
        auto& s=db.sales.get(r.sale);
        auto& t=db.tickets.get(s.ticket);
        if(approve) {
            require(t.status==1&&!s.refunded,"Билет уже возвращён");
            require(db.sessions.get(t.session).start>now(),"Сеанс начался");
            s.refunded=1;
            t.status=3;
        }
        r.cashier=cashier;
        r.status=approve?1:2;
        db.save();
        db.audit("Обработан возврат "+std::to_string(refund));
    }
}
