#include "Cinema.h"
namespace CinemaSystem {
    namespace {
        void menu(const string& title,std::initializer_list<string> options) {
            std::cout<<"\n=== "<<title<<" ===\n";
            int i=1;
            for(auto& s:options)std::cout<<i++<<". "<<s<<'\n';
            std::cout<<"0. Назад / выход\n";
        }
        void safely(const std::function<void()>& action) {
            try {
                action();
            }
            catch(const CinemaException& e) {
                std::cout<<"Ошибка: "<<e.what()<<'\n';
            }
        }
        void show(const Film& f) {
            std::cout<<f.id<<" | "<<f.title<<" | "<<f.genre<<" | "<<f.director<<" | "<<f.duration<<" мин | "<<f.age<<"+ | "<<f.year<<" | рейтинг "<<f.rating<<'\n';
        }
        void show(const Hall& h) {
            std::cout<<h.id<<" | "<<h.name<<" | "<<h.rows<<" рядов, "<<h.seats<<" мест | всего "<<h.capacity()<<'\n';
        }
        Film readFilm(int id) {
            Film f;
            f.id=id;
            f.title=line("Название: ");
            f.genre=line("Жанр: ");
            f.director=line("Режиссёр: ");
            require(!f.title.empty()&&!f.genre.empty()&&!f.director.empty(),"Заполните поля");
            f.duration=number("Длительность (мин): ",1,600);
            f.age=number("Возрастной ценз: ",0,18);
            require(f.age==0||f.age==6||f.age==12||f.age==16||f.age==18,"Допустимо 0, 6, 12, 16, 18");
            f.year=number("Год: ",1888,2100);
            f.rating=decimal("Рейтинг: ",0,10);
            return f;
        }
        Hall readHall(int id) {
            Hall h;
            h.id=id;
            h.name=line("Название: ");
            require(!h.name.empty(),"Название обязательно");
            h.rows=number("Ряды: ",1,50);
            h.seats=number("Мест в ряду: ",1,50);
            return h;
        }
    }
    void MenuManager::films() {
        for(;;) {
            menu("Фильмы",{"Просмотр","Добавление","Редактирование","Удаление","Поиск по названию","Сортировка по названию","Фильтр по жанру"});
            int n=number("Выбор: ",0,7);
            if(!n)return;
            safely([&] {
                if(n==1)for(auto& f:db.films.all())show(*f);
                if(n==2)db.films.add(readFilm(db.films.nextId()));
                if(n==3||n==4) {
                    int id=number("ID фильма: ",1);
                    db.films.get(id);
                    for(auto& s:db.sessions.all())require(s->film!=id,"Фильм связан с сеансом");
                    if(n==3)db.films.get(id)=readFilm(id);
                    else db.films.remove(id);
                }
                if(n==5||n==7) {
                    auto key=line("Строка поиска: ");
                    for(auto& f:db.films.filter([&](const Film& f) {
                        return (n==5?f.title:f.genre).find(key)!=string::npos;
                    }))show(*f);
                }
                if(n==6)for(auto& f:db.films.sorted([](auto& a,auto& b) {
                    return a<b;
                }))show(*f);
                if(n>=2&&n<=4) {
                    db.save();
                    db.audit("Изменение фильмов");
                }
            });
        }
    }
    void MenuManager::halls() {
        for(;;) {
            menu("Залы",{"Просмотр","Добавление","Редактирование","Удаление","Сортировка по вместимости"});
            int n=number("Выбор: ",0,5);
            if(!n)return;
            safely([&] {
                if(n==1)for(auto& h:db.halls.all())show(*h);
                if(n==2)db.halls.add(readHall(db.halls.nextId()));
                if(n==3||n==4) {
                    int id=number("ID зала: ",1);
                    db.halls.get(id);
                    for(auto& s:db.sessions.all())require(s->hall!=id,"Зал связан с сеансом");
                    if(n==3)db.halls.get(id)=readHall(id);
                    else db.halls.remove(id);
                }
                if(n==5)for(auto& h:db.halls.sorted([](auto& a,auto& b) {
                    return a.capacity()<b.capacity();
                }))show(*h);
                if(n>=2&&n<=4) {
                    db.save();
                    db.audit("Изменение залов");
                }
            });
        }
    }
    void MenuManager::schedule(bool futureOnly) {
        auto title=line("Название или жанр (Enter — все): ");
        double limit=decimal("Максимальная базовая цена (0 — без ограничения): ",0,100000);
        for(auto& s:db.sessions.sorted([](auto& a,auto& b) {
            return a.start<b.start;
        })) {
            auto& f=db.films.get(s->film);
            auto& h=db.halls.get(s->hall);
            if((futureOnly&&s->start<=now())||(limit&&s->price>limit)||(f.title.find(title)==string::npos&&f.genre.find(title)==string::npos))continue;
            int free=0;
            for(int r=1;r<=h.rows;++r)for(int c=1;c<=h.seats;++c)if(booking.status(s->id,r,c)==SeatStatus::FREE)++free;
            std::cout<<s->id<<" | "<<f.title<<" | "<<f.age<<"+ | "<<h.name<<" | "<<date(s->start)<<" | от базовой "<<s->price<<" BYN | свободно "<<free<<'\n';
        }
    }
    void MenuManager::sessions() {
        for(;;) {
            menu("Сеансы",{"Просмотр и фильтрация","Добавление","Редактирование","Удаление","Схема мест"});
            int n=number("Выбор: ",0,5);
            if(!n)return;
            safely([&] {
                if(n==1)schedule(false);
                if(n==5)booking.map(number("ID сеанса: ",1));
                if(n>=2&&n<=4) {
                    int id=n==2?db.sessions.nextId():number("ID сеанса: ",1);
                    if(n!=2) {
                        db.sessions.get(id);
                        for(auto& t:db.tickets.all())require(t->session!=id,"Есть история билетов");
                    }
                    if(n==4)db.sessions.remove(id);
                    else {
                        for(auto& f:db.films.all())show(*f);
                        for(auto& h:db.halls.all())show(*h);
                        Session s;
                        s.id=id;
                        s.film=number("ID фильма: ",1);
                        auto& f=db.films.get(s.film);
                        s.hall=number("ID зала: ",1);
                        db.halls.get(s.hall);
                        s.start=readDate();
                        s.price=decimal("Базовая цена: ",.01,100000);
                        for(auto& other:db.sessions.all())if(other->id!=id&&other->hall==s.hall) {
                            auto end=other->start+60*db.films.get(other->film).duration;
                            require(s.start>=end||s.start+60*f.duration<=other->start,"Пересечение сеансов");
                        }
                        if(n==2)db.sessions.add(s);
                        else db.sessions.get(id)=s;
                    }
                    db.save();
                    db.audit("Изменение расписания");
                }
            });
        }
    }
    void MenuManager::listUsers(bool clientsOnly) {
        auto key=line("ФИО или логин (Enter — все): ");
        for(auto& a:db.users.all())if((!clientsOnly||a->role==0)&&(a->name.find(key)!=string::npos||a->login.find(key)!=string::npos))std::cout<<a->id<<" | "<<a->login<<" | "<<a->name<<" | "<<roleName(a->role)<<" | "<<a->phone<<'\n';
    }
    void MenuManager::users(int current) {
        for(;;) {
            menu("Пользователи",{"Просмотр / поиск","Добавление сотрудника","Редактирование","Удаление","Смена роли"});
            int n=number("Выбор: ",0,5);
            if(!n)return;
            safely([&] {
                if(n==1)listUsers();
                else if(n==2) {
                    auto role=number("1 кассир, 2 администратор: ",1,2);
                    db.users.add(auth.inputAccount(role,db.users.nextId()));
                }
                else {
                    int id=number("ID пользователя: ",1);
                    auto& a=db.users.get(id);
                    require(id!=current,"Нельзя менять текущую учётную запись");
                    if(n==3)a=auth.inputAccount(a.role,id);
                    if(n==4||n==5) {
                        for(auto& t:db.tickets.all())require(t->client!=id,"Есть история билетов");
                        for(auto& s:db.sales.all())require(s->cashier!=id,"Есть история продаж");
                        for(auto& r:db.refunds.all())require(r->cashier!=id,"Есть история возвратов");
                        if(n==4)db.users.remove(id);
                        else a.role=number("0 клиент, 1 кассир, 2 администратор: ",0,2);
                    }
                }
                if(n!=1) {
                    db.save();
                    db.audit("Изменение пользователей");
                }
            });
        }
    }
    void MenuManager::report(int cashier) {
        std::ostringstream out;
        out<<std::fixed<<std::setprecision(2)<<"ФИНАНСОВЫЙ ОТЧЁТ "<<date(now())<<'\n';
        double income=0,returned=0,methods[3]= {
        };
        std::map<string,double> days;
        std::map<int,int> movies,staff;
        int count=0;
        for(auto& s:db.sales.all())if(!cashier||s->cashier==cashier) {
            income+=s->getCashFlowDelta();
            methods[s->method]+=s->amount;
            ++count;
            days[date(s->created).substr(0,10)]+=s->amount;
            ++movies[db.sessions.get(db.tickets.get(s->ticket).session).film];
            ++staff[s->cashier];
        }
        for(auto& r:db.refunds.all())if(r->status==1&&(!cashier||r->cashier==cashier)) {
            returned-=r->getCashFlowDelta();
            days[date(r->created).substr(0,10)]+=r->getCashFlowDelta();
        }
        out<<"Продаж: "<<count<<"\nПоступления: "<<income<<" BYN\nВозвраты: "<<returned<<" BYN\nЧистая выручка: "<<income-returned<<" BYN\nНаличные: "<<methods[0]<<"\nКарта: "<<methods[1]<<"\nОнлайн: "<<methods[2]<<"\nПо дням:\n";
        for(auto& [d,v]:days)out<<d<<" | "<<v<<'\n';
        std::vector<std::pair<int,int>> top(movies.begin(),movies.end());
        std::sort(top.begin(),top.end(),[](auto a,auto b) {
            return a.second>b.second;
        });
        out<<"Топ-5 фильмов:\n";
        for(size_t i=0;i<std::min<size_t>(5,top.size());++i)out<<db.films.get(top[i].first).title<<" | "<<top[i].second<<'\n';
        if(!staff.empty()) {
            auto best=std::max_element(staff.begin(),staff.end(),[](auto a,auto b) {
                return a.second<b.second;
            });
            out<<"Лучший кассир: "<<db.users.get(best->first).name<<'\n';
        }
        std::cout<<out.str();
        std::ofstream file(db.root/(cashier?"cashier_report.txt":"financial_report.txt"));
        file<<out.str();
        file.close();
        if(!file)throw FileException("Ошибка отчёта");
    }
    void MenuManager::requests(int id) {
        booking.expire();
        for(auto& t:db.tickets.all())if(t->status==0) {
            t->display(std::cout);
            std::cout<<"Клиент: "<<db.users.get(t->client).name<<'\n';
        }
        int ticket=number("ID брони (0 назад): ");
        if(ticket)booking.confirmReservation(id,ticket,number("Оплата: 0 наличные, 1 карта, 2 онлайн: ",0,2));
    }
    void MenuManager::refundRequests(int id) {
        for(auto& r:db.refunds.all())if(r->status==0)r->display(std::cout);
        int refund=number("ID возврата (0 назад): ");
        if(refund)booking.processRefundRequest(id,refund,number("1 одобрить, 0 отклонить: ",0,1)==1);
    }
    void MenuManager::admin(int id) {
        for(;;) {
            menu("Администратор",{"Фильмы","Залы","Сеансы","Персонал и пользователи","Финансовый отчёт","Резервная копия","Заявки на возврат"});
            int n=number("Выбор: ",0,7);
            if(!n)return;
            safely([&] {
                switch(n) {
                    case 1:films();
                    break;
                    case 2:halls();
                    break;
                    case 3:sessions();
                    break;
                    case 4:users(id);
                    break;
                    case 5:report();
                    break;
                    case 6:db.save();
                    db.backup();
                    std::cout<<"Копия сохранена\n";
                    break;
                    case 7:refundRequests(id);
                    break;
                }
            });
        }
    }
    void MenuManager::cashier(int id) {
        for(;;) {
            menu("Кассир",{"Подтверждение брони и продажа","Возвраты","Регистрация клиента","Поиск клиентов","Схема зала","Отчёт кассира"});
            int n=number("Выбор: ",0,6);
            if(!n)return;
            safely([&] {
                switch(n) {
                    case 1:requests(id);
                    break;
                    case 2:refundRequests(id);
                    break;
                    case 3:auth.registerClient();
                    break;
                    case 4:listUsers(true);
                    break;
                    case 5:booking.map(number("ID сеанса: ",1));
                    break;
                    case 6:report(id);
                    break;
                }
            });
        }
    }
    void MenuManager::client(int id) {
        for(;;) {
            booking.expire();
            menu("Клиент",{"Афиша: поиск и фильтрация","Схема зала","Бронирование","Мои заявки и билеты","Запрос возврата","История возвратов","Отмена брони"});
            int n=number("Выбор: ",0,7);
            if(!n)return;
            safely([&] {
                switch(n) {
                    case 1:schedule(true);
                    break;
                    case 2:booking.map(number("ID сеанса: ",1));
                    break;
                    case 3: {
                        int session=number("ID сеанса: ",1);
                        booking.map(session);
                        int row=number("Ряд: ",1),seat=number("Место: ",1);
                        int ticket=booking.reserveSeat(id,session,row,seat);
                        db.tickets.get(ticket).display(std::cout);
                        std::cout<<"Бронь действует 15 минут\n";
                        break;
                    }
                    case 4:for(auto& t:db.tickets.all())if(t->client==id) {
                        booking.receipt(t->id,std::cout);
                        for(auto& s:db.sales.all())if(s->ticket==t->id)std::cout<<"ID продажи: "<<s->id<<'\n';
                    }
                    break;
                    case 5: {
                        int sale=number("ID продажи: ",1);
                        auto reason=line("Причина: ");
                        booking.refundTicket(id,sale,reason);
                        break;
                    }
                    case 6:for(auto& r:db.refunds.all())if(db.tickets.get(db.sales.get(r->sale).ticket).client==id)r->display(std::cout);
                    break;
                    case 7: {
                        auto& t=db.tickets.get(number("ID брони: ",1));
                        require(t.client==id&&t.status==0,"Нельзя отменить бронь");
                        t.status=2;
                        db.save();
                        break;
                    }
                }
            });
        }
    }
    void MenuManager::run() {
        db.load();
        for(;;) {
            booking.expire();
            menu("Кинотеатр",{"Вход","Регистрация клиента"});
            int n=number("Выбор: ",0,2);
            if(!n) {
                db.save();
                db.backup();
                return;
            }
            safely([&] {
                if(n==2) {
                    auth.registerClient();
                    return;
                }
                int id=auth.login();
                auto p=Person::create(db.users.get(id));
                std::cout<<"Здравствуйте, "<<p->name()<<" ("<<p->roleName()<<")\n";
                switch(db.users.get(id).role) {
                    case 0:client(id);
                    break;
                    case 1:cashier(id);
                    break;
                    case 2:admin(id);
                    break;
                    default:throw ValidationException("Неизвестная роль");
                }
            });
        }
    }
}
