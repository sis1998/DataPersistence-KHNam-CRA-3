#define NOMINMAX
#include <windows.h>
#include <iostream>
#include <limits>
#include <string>
#include "Repository.h"

static void printMenu()
{
    std::cout << "\n===== 데이터 관리 시스템 =====\n"
              << "1. 전체 조회\n"
              << "2. ID로 조회\n"
              << "3. 레코드 추가\n"
              << "4. 레코드 수정\n"
              << "5. 레코드 삭제\n"
              << "0. 종료\n"
              << "선택: ";
}

static int readInt(const std::string& prompt)
{
    int v;
    while (true) {
        std::cout << prompt;
        if (std::cin >> v) {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return v;
        }
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "숫자를 입력해주세요.\n";
    }
}

static std::string readLine(const std::string& prompt)
{
    std::string s;
    std::cout << prompt;
    std::getline(std::cin, s);
    return s;
}

int main()
{
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);

    try {
        Repository repo("data/records.json");

        while (true) {
            printMenu();

            int choice;
            if (!(std::cin >> choice)) {
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                std::cout << "숫자를 입력해주세요.\n";
                continue;
            }
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

            switch (choice) {
            case 0:
                std::cout << "종료합니다.\n";
                return 0;

            case 1: {
                auto records = repo.readAll();
                if (records.empty()) {
                    std::cout << "레코드가 없습니다.\n";
                } else {
                    std::cout << "\n  ID   Name                 Value\n"
                              << "  --   ----                 -----\n";
                    for (const auto& r : records)
                        std::cout << "  " << r.id << "\t " << r.name << "\t\t " << r.value << '\n';
                }
                break;
            }

            case 2: {
                int id = readInt("ID: ");
                auto r = repo.readById(id);
                if (!r)
                    std::cout << "ID " << id << " 에 해당하는 레코드가 없습니다.\n";
                else
                    std::cout << "  ID: " << r->id
                              << "  Name: " << r->name
                              << "  Value: " << r->value << '\n';
                break;
            }

            case 3: {
                std::string name  = readLine("이름: ");
                std::string value = readLine("값: ");
                auto r = repo.create(name, value);
                std::cout << "생성 완료 — ID: " << r.id << '\n';
                break;
            }

            case 4: {
                int id            = readInt("수정할 ID: ");
                std::string name  = readLine("새 이름: ");
                std::string value = readLine("새 값: ");
                if (repo.update(id, name, value))
                    std::cout << "수정 완료.\n";
                else
                    std::cout << "ID " << id << " 에 해당하는 레코드가 없습니다.\n";
                break;
            }

            case 5: {
                int id = readInt("삭제할 ID: ");
                if (repo.remove(id))
                    std::cout << "삭제 완료.\n";
                else
                    std::cout << "ID " << id << " 에 해당하는 레코드가 없습니다.\n";
                break;
            }

            default:
                std::cout << "잘못된 선택입니다. (0-5)\n";
            }
        }
    }
    catch (const std::exception& e) {
        std::cerr << "치명적 오류: " << e.what() << '\n';
        return 1;
    }
}
