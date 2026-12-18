#pragma once
#include <algorithm>
#include <cmath>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <map>
#include <memory>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
namespace CinemaSystem {
    using std::string;
    namespace fs = std::filesystem;
    class CinemaException : public std::runtime_error {
        public: using runtime_error::runtime_error;
    };
    class ValidationException : public CinemaException {
        public: using CinemaException::CinemaException;
    };
    class BookingException : public CinemaException {
        public: using CinemaException::CinemaException;
    };
    class FileException : public CinemaException {
        public: using CinemaException::CinemaException;
    };
    inline void require(bool ok, const string& message) {
        if (!ok) throw ValidationException(message);
    }
    inline long long now() {
        return std::time(nullptr);
    }
    inline double money(double x) {
        return std::round(x * 100)/100;
    }
    string line(const string& prompt);
    int number(const string& prompt, int low=0, int high=1000000);
    double decimal(const string& prompt, double low, double high);
    string password();
    string hashPassword(const string& password, const string& salt);
    string salt();
    long long readDate();
    string date(long long t);
    std::tm local(long long t);
    class AuditLog {
        std::unique_ptr<string[]> entries;
        size_t count=0, capacity=8;
        public:
        AuditLog(): entries(new string[8]) {
        }
        void add(const string& text);
        void save(const fs::path& path) const;
    };
    class AppLogger {
        AppLogger()=default;
        public:
        AppLogger(const AppLogger&)=delete;
        AppLogger& operator=(const AppLogger&)=delete;
        static AppLogger& instance() {
            static AppLogger logger;
            return logger;
        }
        void write(const fs::path& path,const string& text) const;
    };
    template<class T> class Repository {
        std::vector<std::shared_ptr<T>> rows;
        public:
        const auto& all() const {
            return rows;
        }
        T& get(int id) const {
            for (const auto& p: rows) if(p->id==id) return *p;
            throw ValidationException("Запись не найдена");
        }
        int nextId() const {
            int n=0;
            for(auto& p:rows) n=std::max(n,p->id);
            return n+1;
        }
        void add(const std::vector<T>& values) {
            for(const auto& value:values) add(value);
        }
        void add(T value) {
            for(auto& p:rows) require(p->id!=value.id,"Повтор ID");
            rows.push_back(std::make_shared<T>(std::move(value)));
        }
        void remove(int id) {
            get(id);
            std::erase_if(rows,[=](auto& p) {
                return p->id==id;
            });
        }
        template<class P> auto filter(P predicate) const {
            std::vector<std::shared_ptr<T>> result;
            for(auto& p:rows) if(predicate(*p)) result.push_back(p);
            return result;
        }
        template<class P> auto sorted(P predicate) const {
            auto result=rows;
            std::sort(result.begin(),result.end(),[&](auto& a,auto& b) {
                return predicate(*a,*b);
            });
            return result;
        }
        void load(const fs::path& path) {
            std::ifstream in(path);
            if(!in) throw FileException("Не открыт файл: "+path.string());
            Repository temp;
            string row;
            while(std::getline(in,row)) {
                if(row.empty()) continue;
                std::istringstream stream(row);
                T x {
                };
                if(!(stream>>x)) throw FileException("Ошибка записи: "+path.string());
                stream>>std::ws;
                if(!stream.eof()) throw FileException("Лишние поля: "+path.string());
                temp.add(std::move(x));
            }
            if(in.bad()) throw FileException("Ошибка чтения");
            rows.swap(temp.rows);
        }
        void save(const fs::path& path) const {
            auto tmp=path;
            tmp += ".tmp";
            std::ofstream out(tmp);
            if(!out) throw FileException("Ошибка открытия файла");
            for(auto& p:rows) out<<*p<<'\n';
            out.close();
            if(!out) throw FileException("Ошибка записи");
            fs::rename(tmp,path);
        }
    };
}
