#define _CRT_SECURE_NO_WARNINGS
#include "Core.h"
#include <filesystem>
#ifdef _WIN32
#include <conio.h>
#else
#include <termios.h>
#include <unistd.h>
#endif
namespace CinemaSystem {
    string line(const string& prompt) {
        std::cout<<prompt;
        string s;
        if(!std::getline(std::cin,s)) throw std::ios_base::failure("Конец ввода");
        return s;
    }
    int number(const string& prompt,int low,int high) {
        for(;;) {
            std::istringstream in(line(prompt));
            int n;
            char extra;
            if(in>>n && !(in>>extra) && n>=low && n<=high) return n;
            std::cout<<"Введите целое число от "<<low<<" до "<<high<<'\n';
        }
    }
    double decimal(const string& prompt,double low,double high) {
        for(;;) {
            auto s=line(prompt);
            std::replace(s.begin(),s.end(),',','.');
            std::istringstream in(s);
            double n;
            char extra;
            if(in>>n && !(in>>extra) && std::isfinite(n) && n>=low && n<=high) return n;
            std::cout<<"Некорректное число\n";
        }
    }
    string password() {
        std::cout<<"Пароль: "<<std::flush;
        string p;
#ifdef _WIN32
        for(int c; (c=_getch())!=13;) {
            if(c==8) {
                if(!p.empty()) {
                    p.pop_back();
                    std::cout<<"\b \b";
                }
            }
            else if(c>=32&&c<127) {
                p+=char(c);
                std::cout<<'*';
            }
        }
        std::cout<<'\n';
#else
        termios old {
        }, changed {
        };
        bool tty=tcgetattr(STDIN_FILENO,&old)==0;
        if(tty) {
            changed=old;
            changed.c_lflag &= ~ECHO;
            tcsetattr(STDIN_FILENO,TCSANOW,&changed);
        }
        bool ok=bool(std::getline(std::cin,p));
        if(tty)tcsetattr(STDIN_FILENO,TCSANOW,&old);
        std::cout<<'\n';
        if(!ok)throw std::ios_base::failure("Конец ввода");
#endif
        return p;
    }
    // Учебный солёный хеш, не промышленная криптография.
    string hashPassword(const string& p,const string& s) {
        unsigned long long h=14695981039346656037ULL;
        for(int i=0;i<10000;++i) for(unsigned char c:s+p) {
            h^=c;
            h*=1099511628211ULL;
            h^=h>>32;
        }
        std::ostringstream out;
        out<<std::hex<<h;
        return out.str();
    }
    string salt() {
        std::random_device rd;
        std::ostringstream out;
        out<<std::hex<<rd()<<rd();
        return out.str();
    }
    std::tm local(long long t) {
        auto v=static_cast<std::time_t>(t);
        return *std::localtime(&v);
    }
    string date(long long t) {
        auto tm=local(t);
        std::ostringstream out;
        out<<std::put_time(&tm,"%Y-%m-%d %H:%M");
        return out.str();
    }
    long long readDate() {
        auto s=line("Дата и время (ГГГГ-ММ-ДД ЧЧ:ММ): ");
        std::tm tm {
        };
        std::istringstream in(s);
        in>>std::get_time(&tm,"%Y-%m-%d %H:%M");
        require(!in.fail(),"Неверная дата");
        tm.tm_isdst=-1;
        auto t=std::mktime(&tm);
        require(t>now()&&date(t)==s,"Дата должна быть корректной и будущей");
        return t;
    }
    void AuditLog::add(const string& text) {
        if(count==capacity) {
            auto next=std::make_unique<string[]>(capacity*2);
            for(size_t i=0;i<count;++i)next[i]=entries[i];
            entries=std::move(next);
            capacity*=2;
        }
        entries[count++]=date(now())+" "+text;
    }
    void AuditLog::save(const fs::path& path) const {
        std::ofstream out(path,std::ios::app);
        for(size_t i=0;i<count;++i)out<<entries[i]<<'\n';
        out.close();
        if(!out)throw FileException("Ошибка журнала");
    }
    void AppLogger::write(const fs::path& path,const string& text)const {
        AuditLog log;
        log.add(text);
        log.save(path);
    }
}
