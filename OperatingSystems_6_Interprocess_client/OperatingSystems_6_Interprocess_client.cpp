// client.cpp
#include <windows.h>
#include <iostream>
#include <vector>

using namespace std;

const wchar_t* PIPE_NAME = L"\\\\.\\pipe\\MaxNumberPipe";
const int BUFFER_SIZE = 4096;

int findMax(const vector<int>& data) {
    if (data.empty()) return INT_MIN;

    int maxVal = data[0];
    for (int val : data) {
        if (val > maxVal) {
            maxVal = val;
        }
    }
    return maxVal;
}

int main() {
    SetConsoleCP(1251);
    SetConsoleOutputCP(1251);

    cout << "=== КЛИЕНТ ЗАПУЩЕН ===" << endl;

    // Подключаемся к серверу
    HANDLE hPipe = CreateFile(
        PIPE_NAME,
        GENERIC_READ | GENERIC_WRITE,
        0,
        NULL,
        OPEN_EXISTING,
        0,
        NULL
    );

    if (hPipe == INVALID_HANDLE_VALUE) {
        cerr << "Ошибка подключения к серверу. Убедитесь, что сервер запущен." << endl;
        cerr << "Код ошибки: " << GetLastError() << endl;
        system("pause");
        return 1;
    }

    // Переключаемся в режим сообщений
    DWORD mode = PIPE_READMODE_MESSAGE;
    SetNamedPipeHandleState(hPipe, &mode, NULL, NULL);

    cout << "Подключен к серверу" << endl;

    // Получаем размер блока
    int blockSize;
    DWORD bytesRead;

    if (!ReadFile(hPipe, &blockSize, sizeof(blockSize), &bytesRead, NULL) || bytesRead != sizeof(blockSize)) {
        // Проверяем, не завершил ли сервер работу
        char endMsg[5];
        if (ReadFile(hPipe, endMsg, 4, &bytesRead, NULL) && strcmp(endMsg, "DONE") == 0) {
            cout << "Сервер завершил обработку всех блоков" << endl;
        }
        else {
            cerr << "Ошибка чтения размера блока" << endl;
        }
        CloseHandle(hPipe);
        system("pause");
        return 1;
    }

    // Проверяем, не сигнал ли это о завершении
    if (blockSize == 0) {
        cout << "Нет данных для обработки" << endl;
        CloseHandle(hPipe);
        system("pause");
        return 0;
    }

    cout << "Получен блок данных. Размер: " << blockSize << " чисел" << endl;

    // Получаем данные блока
    vector<int> data(blockSize);
    int totalBytes = blockSize * sizeof(int);
    int bytesReceived = 0;

    while (bytesReceived < totalBytes) {
        DWORD chunkRead;
        if (!ReadFile(hPipe, reinterpret_cast<char*>(data.data()) + bytesReceived,
            totalBytes - bytesReceived, &chunkRead, NULL)) {
            cerr << "Ошибка чтения данных" << endl;
            CloseHandle(hPipe);
            system("pause");
            return 1;
        }
        bytesReceived += chunkRead;
    }

    // Находим максимальное число в блоке
    int maxValue = findMax(data);
    cout << "Найден максимум в блоке: " << maxValue << endl;

    // Отправляем результат серверу
    DWORD bytesWritten;
    if (!WriteFile(hPipe, &maxValue, sizeof(maxValue), &bytesWritten, NULL)) {
        cerr << "Ошибка отправки результата" << endl;
        CloseHandle(hPipe);
        system("pause");
        return 1;
    }

    cout << "Результат отправлен серверу" << endl;

    // Закрываем соединение
    FlushFileBuffers(hPipe);
    CloseHandle(hPipe);

    cout << "Работа клиента завершена" << endl;
    system("pause");
    return 0;
}