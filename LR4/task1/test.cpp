#include <thread>
#include <system_error>
#include "test.h"
using namespace std;

void Semaphore::acquire(){
    unique_lock<mutex> lock(m);
    while (!available){
        ready.wait(lock);
    }
    available = false;
}

void Semaphore::release(){
    lock_guard<mutex> lock(m);
    available = true;
    ready.notify_one();
}

Barrier::Barrier(int n){
    total = n;
}

bool Barrier::wait(){
    unique_lock<mutex> lock(m);
    if (stopped){
        return false;
    }
    int current = round;
    ++arrived;
    if (arrived == total){
        // Последний поток открывает барьер и начинает новый раунд
        arrived = 0;
        ++round;
        ready.notify_all();
    } else {
        while (round == current && !stopped){
            ready.wait(lock);
        }
    }
    return !stopped;
}

void Barrier::stop(){
    lock_guard<mutex> lock(m);
    stopped = true;
    ready.notify_all();
}

Test::Test(int type, int n, int steps) : line(n){
    this->type = type;
    this->n = n;
    this->steps = steps;
    res.reserve(n * steps);
    if (type == 3){
        res.resize(n * steps, ' '); // для барьера заранее отводим каждому своё место
    }
}

// Если сейчас кто-то пишет, засыпаем и ждём освобождения места
void Test::addMonitor(char c){
    unique_lock<mutex> lock(m);
    while (!freePlace){
        wait.wait(lock);
    }
    freePlace = false;
    lock.unlock();

    res += c;

    lock.lock();
    freePlace = true;
    lock.unlock();
    wait.notify_one();
}

void Test::work(int id){
    char c = 'A' + id;
    if (!line.wait()){
        return; // не удалось запустить все потоки
    }
    for (int i = 0; i < steps; ++i){
        if (type == 1){
            lock_guard<mutex> lock(m);
            res += c;
        } else if (type == 2){
            sem.acquire();
            res += c;
            sem.release();
        } else if (type == 3){
            res[i * n + id] = c;
            line.wait(); // ждём, пока все запишут по символу
        } else if (type == 4){
            while (busy.test_and_set()){
                // SpinLock постоянно проверяет флаг
            }
            res += c;
            busy.clear();
        } else if (type == 5){
            while (busy.test_and_set()){
                this_thread::yield(); // SpinWait уступает время другим потокам
            }
            res += c;
            busy.clear();
        } else {
            addMonitor(c);
        }
    }
}

int Test::Run(){
    thread threads[16];
    int count = 0;
    try {
        for (; count < n; ++count){
            threads[count] = thread(&Test::work, this, count);
        }
    } catch (const system_error&){
        // Уже запущенные потоки не должны ждать тех, кто не смог стартовать
        line.stop();
    }
    for (int i = 0; i < count; ++i){
        threads[i].join();
    }
    if (count != n || res.find(' ') != string::npos){
        return -1;
    }
    return (int)res.size();
}
