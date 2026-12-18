#include "Cinema.h"
namespace CinemaSystem {
    void DataManager::save() const {
        fs::create_directories(root);
        films.save(root/"films.txt");
        halls.save(root/"halls.txt");
        sessions.save(root/"sessions.txt");
        users.save(root/"users.txt");
        tickets.save(root/"tickets.txt");
        sales.save(root/"sales.txt");
        refunds.save(root/"refunds.txt");
    }
    void DataManager::load() {
        fs::create_directories(root);
        if(!fs::exists(root/"users.txt")) {
            require(!fs::exists(root/"films.txt"),"Неполная база данных");
            seed();
            save();
            audit("Создана начальная база");
            return;
        }
        films.load(root/"films.txt");
        halls.load(root/"halls.txt");
        sessions.load(root/"sessions.txt");
        users.load(root/"users.txt");
        tickets.load(root/"tickets.txt");
        sales.load(root/"sales.txt");
        refunds.load(root/"refunds.txt");
        // Контроль ссылок и допустимых значений после чтения файлов.
        for (const auto& f : films.all()) {
            require(f->id > 0 && f->duration > 0 && f->rating >= 0 && f->rating <= 10,
            "Некорректный фильм в файле");
        }
        for (const auto& h : halls.all()) {
            require(h->rows >= 1 && h->rows <= 50 && h->seats >= 1 && h->seats <= 50,
            "Некорректная конфигурация зала");
        }
        for (const auto& a : users.all()) {
            require(a->role >= 0 && a->role <= 2 && a->type >= 0 && a->type <= 4,
            "Некорректная роль или категория клиента");
        }
        for (const auto& session : sessions.all()) {
            films.get(session->film);
            halls.get(session->hall);
            require(session->price > 0, "Некорректная цена сеанса");
        }
        for (const auto& ticket : tickets.all()) {
            const auto& session = sessions.get(ticket->session);
            halls.get(session.hall).category(ticket->row, ticket->seat);
            users.get(ticket->client);
            require(ticket->status >= 0 && ticket->status <= 3 && ticket->price >= 0,
            "Некорректный билет");
        }
        for (const auto& sale : sales.all()) {
            tickets.get(sale->ticket);
            users.get(sale->cashier);
            require(sale->method >= 0 && sale->method <= 2 && sale->amount >= 0,
            "Некорректная продажа");
        }
        for (const auto& refund : refunds.all()) {
            sales.get(refund->sale);
            if (refund->cashier) users.get(refund->cashier);
            require(refund->status >= 0 && refund->status <= 2 && refund->amount >= 0,
            "Некорректный возврат");
        }
    }
    void DataManager::seed() {
        films.add({1,"Интерстеллар","Фантастика","Кристофер Нолан",169,12,2014,8.7});
        films.add({2,"Король Лев","Мультфильм","Роджер Аллерс",88,0,1994,8.5});
        films.add({3,"Начало","Фантастика","Кристофер Нолан",148,16,2010,8.8});
        halls.add({1,"VIP",25,25});
        halls.add({2,"Красный зал",12,16});
        halls.add({3,"Синий зал",10,14});
        halls.add({4,"Малый зал",6,10});
        auto start=now()+86400;
        sessions.add({1,1,2,start,14});
        sessions.add({2,2,3,start+3600,10});
        sessions.add({3,3,4,start+7200,12});
        const string logins[]= {
            "admin","cashier","client"
        };
        const string names[]= {
            "Администратор","Кассир","Клиент"
        };
        for(int i=0;i<3;++i) {
            Account a;
            a.id=i+1;
            a.login=logins[i];
            a.name=names[i];
            a.role=2-i;
            a.salt=salt();
            a.hash=hashPassword(a.login+"123",a.salt);
            users.add(a);
        }
    }
    void DataManager::backup()const {
        auto dest=root/"Backup";
        fs::create_directories(dest);
        for(auto& entry:fs::directory_iterator(root)) if(entry.is_regular_file()&&entry.path().extension()==".txt")fs::copy_file(entry.path(),dest/entry.path().filename(),fs::copy_options::overwrite_existing);
    }
    void DataManager::audit(const string& message)const {
        AppLogger::instance().write(root/"audit.txt",message);
    }
    int AuthManager::login() {
        auto login=line("Логин: ");
        auto p=password();
        for(auto& a:db.users.all())if(a->login==login) {
            require(a->locked<=now(),"Аккаунт временно заблокирован");
            if(a->hash!=hashPassword(p,a->salt)) {
                if(++a->failures>=5) {
                    a->locked=now()+300;
                    a->failures=0;
                }
                db.save();
                throw ValidationException("Неверный логин или пароль");
            }
            a->failures=0;
            a->locked=0;
            db.save();
            db.audit("Вход: "+login);
            return a->id;
        }
        throw ValidationException("Неверный логин или пароль");
    }
    Account AuthManager::inputAccount(int role,int id) {
        Account a;
        a.id=id;
        a.role=role;
        a.login=line("Логин: ");
        require(!a.login.empty()&&a.login.find_first_of(" \t")==string::npos,"Некорректный логин");
        for(auto& p:db.users.all())require(p->id==id||p->login!=a.login,"Логин занят");
        auto p=password();
        require(p.size()>=8&&p.find_first_of("0123456789")!=string::npos&&p.find_first_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ")!=string::npos,"Пароль: минимум 8 символов, буква и цифра");
        a.salt=salt();
        a.hash=hashPassword(p,a.salt);
        a.name=line("ФИО: ");
        require(!a.name.empty(),"ФИО обязательно");
        a.phone=line("Телефон: ");
        a.email=line("Email: ");
        a.age=number("Возраст: ",1,120);
        if(role==0)a.type=number("Категория (0 обычный, 1 студент, 2 пенсионер, 3 ребёнок, 4 VIP): ",0,4);
        else a.salary=decimal("Оклад: ",0,100000);
        return a;
    }
    void AuthManager::registerClient() {
        db.users.add(inputAccount(0,db.users.nextId()));
        db.save();
        db.audit("Регистрация клиента");
        std::cout<<"Регистрация завершена\n";
    }
}
