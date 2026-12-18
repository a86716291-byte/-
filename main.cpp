#include "Cinema.h"
#ifdef _WIN32
#include <windows.h>
#else
#include <sys/file.h>
#include <fcntl.h>
#include <unistd.h>
#endif
namespace {
    class ApplicationLock {
#ifdef _WIN32
        HANDLE handle=INVALID_HANDLE_VALUE;
#else
        int fd=-1;
#endif
        public:
        ApplicationLock() {
            std::filesystem::create_directories("CinemaData");
#ifdef _WIN32
            handle=CreateFileW(L"CinemaData/instance.lock",GENERIC_READ|GENERIC_WRITE,0,nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
            if(handle==INVALID_HANDLE_VALUE)throw CinemaSystem::CinemaException("База уже открыта или недоступна");
#else
            fd=open("CinemaData/instance.lock",O_CREAT|O_RDWR,0600);
            if(fd<0)throw CinemaSystem::CinemaException("Файл блокировки недоступен");
            if(flock(fd,LOCK_EX|LOCK_NB)!=0) {
                close(fd);
                throw CinemaSystem::CinemaException("База уже открыта");
            }
#endif
        }
        ~ApplicationLock() {
#ifdef _WIN32
            CloseHandle(handle);
#else
            close(fd);
#endif
        }
        ApplicationLock(const ApplicationLock&)=delete;
        ApplicationLock& operator=(const ApplicationLock&)=delete;
    };
}
int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif
    try {
        ApplicationLock lock;
        std::cout<<std::fixed<<std::setprecision(2);
        CinemaSystem::MenuManager app;
        app.run();
        return 0;
    }
    catch(const std::exception& e) {
        std::cerr<<"Ошибка: "<<e.what()<<'\n';
        return 1;
    }
}
