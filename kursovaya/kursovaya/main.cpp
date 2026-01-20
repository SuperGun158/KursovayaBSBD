#define _SILENCE_ALL_CXX17_DEPRECATION_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#include <thread>
#include <chrono>
#include <SFML/Window.hpp>
#include <SFML/Graphics.hpp>
#include <iostream>
#include <Windows.h>
#include <cstdlib>
#include <fstream>
#include <libpq-fe.h>
#include <string>
#include <map>
#include <utility>
#include <queue>
#include <locale>
#include <codecvt>
#include <cmath>
#include <sstream>
#include <algorithm>
#include <time.h>

std::wstring _wpath;

std::string _sellerlirika = "SELECT * FROM Products.lirika";
std::string _sql = "host = localhost port = 5433 dbname = Apteka_Lirika user = pokup password = 52";
bool _logtry = false;
std::queue<std::string> _filter;
std::queue<std::string> _sort;
bool _issorted = false;
bool _isfilter = false;
std::string _error = "";
bool _input[10] = {true, true, true, true, true, true, true, true, true, true};
bool _connect = false;
int _state{ 0 };
int _cellmn{ 0 };
sf::Font const _font("arial.ttf");
std::array<std::string, 4> _buffercell;
std::map<std::string, std::pair<std::string, std::string>> _cart;
std::queue<std::string> _cartdel;
std::map<std::string, int> _orderseller;
int _orderindx;
std::map <int, std::string> _selleradd;
bool _bufrest = false;
std::string _sellersearch = "";
bool _lirrest = false;
std::string _filtersel = "";
bool _isfiltersel = false;
std::string _sortsel = "";
std::string _tryadd = "";
std::queue<std::string> _cookies;

std::string escapeString(const std::string& input) {
    std::ostringstream oss;

    for (char c : input) {
        switch (c) {
        case '\'':
            oss << "''";
            break;
        case '\"':
            oss << "\\\"";
            break;
        case '\\':
            oss << "\\\\";
            break;
        case '\n':
            oss << "\\n";
            break;
        case '\r':
            oss << "\\r";
            break;
        case '\t':
            oss << "\\t";
            break;
        case '\0':
            oss << "\\0";
            break;
        case '\b':
            oss << "\\b";
            break;
        case '\x1A':
            oss << "\\Z";
            break;
        case ';':
            oss << "\\;";
            break;
        default:
            oss << c;
        }
    }

    return oss.str();
}

std::wstring utf8_to_wstring(const std::string& str);

class Seller {
public:
    std::string index;
    std::string nick;
    std::string pass;

    Seller() {
        this->index = "52";
        this->nick = "z";
        this->pass = "z";
    }
    void AddResult(PGresult* result) {
        this->index = PQgetvalue(result, 0, 0);
        this->nick = PQgetvalue(result, 0, 1);
        this->pass = PQgetvalue(result, 0, 2);
    }
};


class Request {
public:
    int index = 0;
    std::string type = "";
    std::wstring path = L"";
    std::map <std::string, int> map;
    std::string address = "";
    Request* next = nullptr;
    Request(int index, std::string type, std::wstring path, std::map <std::string, int> map, std::string address) {
        this->index = index;
        this->type = type;
        this->path = path;
		this->map = map;
        this->next = nullptr;
        this->address = address;
    }

    Request() {
        index = 0;
        type = "";
        path = L"";
        next = nullptr;
    }

    void SetNext(Request* elem) {
        next = elem;
    }

};

class Buffer {
    Request* first;
    Request* last;
    int count = 0;

public:
    Buffer(Request* first)
    {
        count++;
        this->first = first;
        this->last = this->first;
    }

    Buffer(PGresult* result)
    {
        this->first = new Request();
        this->last = this->first;
        AddResult(result);
        Request* second = this->first->next;
        this->first->next = nullptr;
        delete this->first;
        this->first = second;

    }
    Buffer()
    {
        this->first = nullptr;
        this->last = nullptr;

    }

    ~Buffer()
    {
        if (first == nullptr) return;
        Request* next = this->first->next;
        while (first != nullptr)
        {
            next = this->first->next;
            this->first->next = nullptr;
            delete this->first;
            this->first = next;
        };
    }
    void Add(int index, std::string type, std::wstring path, std::map <std::string, int> map, std::string address) {
        last->SetNext(new Request(index, type, path, map, address));
        last = last->next;
        count++;
    }
    std::pair<std::wstring, int> Path(std::string str) {
        int i = 0;

        for (const char& x : str) {
            if (x == ';') {
                return std::make_pair(utf8_to_wstring(str.substr(0, i)), i + 1);
            }
			i++;
		}
		return std::make_pair(L"", -1);
    }
    std::pair<std::string, int> Address(std::string str, int index) {
        int i = 0;
        str = str.substr(index);
        for (const char& x : str) {
            if (x == ';') {
                return std::make_pair(str.substr(0, i), i + 1 + index);
            }
            i++;
        }
        return std::make_pair("", -1);
    }
    std::map <std::string, int> Map(std::string str, int index) {
        str = str.substr(index);
        index = 0;
        std::string buf = "";
        bool flag = false;
        std::map <std::string, int> map;
        int i = 0;
        for (const char& x : str) {
            if (x == ';') {
                if (!flag) {
                    buf = str.substr(index, i);
                    index += i + 1;
                    i = -1;
                    flag = true;
                }
                else {
                    map[buf] = std::stoi(str.substr(index, i));
                    index += i + 1;
                    i = -1;
                    flag = false;
                }
			}
            i++;
        }
        return map;
    }
    void AddResult(PGresult* result) {
        std::string str1, str2, str3;
        std::wstring path = L"";
        int rows = PQntuples(result);
        int cols = 3;
        for (int i = 0; i < rows; i++) {
            str1.assign(PQgetvalue(result, i, 0));
            str2.assign(PQgetvalue(result, i, 1));
            str3.assign(PQgetvalue(result, i, 2));
            std::pair<std::wstring, int> p = Path(str3);
            if (p.second == -1) {
                continue;
			}
			path = p.first;
            std::pair<std::string, int> zov = Address(str3, p.second);
            Add(std::stoi(str1), str2, path, Map(str3, zov.second), zov.first);
        }
    }
    Request* GetRequesr(int index) {
        if (index >= count) { return nullptr; }
        Request* next = this->first;
		for (int i = 0; i < index; i++) {
			next = next->next;
		}
		return next;
    }
    Request* GetFirst() {
		return this->first;
	}
    int GetCount() {
		return count;
    }
};

class Lirika;

class Pack {
    friend class Lirika;
public:
    std::string name = "";
    int index = 0;
    double price = 0;
    double quality = 0;
    Pack* next = nullptr;

	Pack(std::string name, int index, double price, double quality) {
        this->name = name;
        this->index = index;
		this->price = price;
		this->quality = quality;
        this->next = nullptr;
    }

    Pack() {
        name = "";
        index = 0;
        price = 0;
        quality = 0;
        next = nullptr;
    }

    void SetNext(Pack* elem) {
        next = elem;
    }
};

class Lirika {
    Pack* first;
    Pack* last;
    std::map<std::string, int> count;
    std::map<std::string, double> male_price;
    std::map<std::string, double> male_quality;

public:
    Lirika(Pack* first)
    {
        this->first = first;
        this->last = this->first;
    }

    Lirika(PGresult* result)
    {
        this->first = new Pack();
        this->last = this->first;
        AddResult(result);
        if (this->first->next != nullptr) {
            Pack* second = this->first->next;
            this->first->next = nullptr;
            delete this->first;
            this->first = second;
        }
        else {
            delete first;
            first = nullptr;
        }
    }

    ~Lirika()
    {
        if (first == nullptr) return;
        Pack* next = this->first->next;
        while (first != nullptr)
        {
            next = this->first->next;
            this->first->next = nullptr;
            delete this->first;
            this->first = next;
        };
    }

    void Add(std::string name, int index, double price, double quality) {
        last->SetNext(new Pack(name, index, price, quality));
        last = last->next;
        if (count.count(name)) count[name] += 1;
        else count[name] = 1;
        if (male_price.count(name)) male_price[name] += price;
        else male_price[name] = price;
		if (male_quality.count(name)) male_quality[name] += quality;
		else male_quality[name] = quality;
    }

    std::string MonDob(std::string money) 
    {
        money = money.erase(money.size() - 2, 2);
        for (int i = 0; i < money.size(); i++) {
            if (money[i] == ',') {
				money[i] = '.';
                break;
			}
        }
        return money;
	}

    void AddResult(PGresult* result) {
        std::string str1, str2, str3, str4;
		int rows = PQntuples(result);
        int cols = 4;
		for (int i = 0; i < rows; i++) {
            str1.assign(PQgetvalue(result, i, 4));
            str2.assign(PQgetvalue(result, i, 0));
            str3 = MonDob(str3.assign(PQgetvalue(result, i, 7)));
            str4.assign(PQgetvalue(result, i, 5));
            Add(str1, std::stoi(str2), std::stod(str3), std::stod(str4));
		}
        for (const auto& [name, price] : male_price) {
            male_price[name] /= count[name];
        }
        for (const auto& [name, quality] : male_quality) {
            male_quality[name] /= count[name];
        }
    }
    std::array<std::string, 4> Buy(std::string name) {
        std::array<std::string, 4> buffer = { name, std::to_string(count[name]), std::to_string(male_price[name]), std::to_string(male_quality[name])};
		return buffer;
	}
    std::map<std::string, int> GetCount() {
		return count;
    }

    std::map<std::string, double> GetMeanPrice() {
		return male_price;
    }

    std::map<std::string, double> GetMeanQuality() {
        return male_quality;
    }

    void FiltCount(int countn, char znam) {
		if (znam == '>')
		{
			for (const auto& [name, index] : count)
			{
				if (index > countn) _filter.push(name);
			}
		}
		else if (znam == '<')
		{
			for (const auto& [name, index] : count)
			{
				if (index < countn) _filter.push(name);
			}
		}
	}

    Pack* GetFirst() {
		return this->first;
	}

    void FiltPrice(double pricen, char znam) {
		if (znam == '>')
		{
			for (const auto& [name, price] : male_price)
			{
				if (price > pricen) _filter.push(name);
			}
		}
		else if (znam == '<')
		{
			for (const auto& [name, price] : male_price)
			{
				if (price < pricen) _filter.push(name);
			}
		}
	}

    void FiltQuality(double qualityn, char znam) {
		if (znam == '>')
		{
			for (const auto& [name, quality] : male_quality)
			{
				if (quality > qualityn) _filter.push(name);
			}
		}
		else if (znam == '<')
		{
			for (const auto& [name, quality] : male_quality)
			{
				if (quality < qualityn) _filter.push(name);
			}
		}
	}

    void SortCount() {
        int countn = 0;
        std::string namez = "";
        std::map copcount = count;
        while (!copcount.empty())
		{
            countn = INT_MAX;
            for (const auto& [name, index] : copcount)
            {
                if (countn >= index) {
                    countn = index;
                    namez = name;
                }
            }
            copcount.erase(namez);
            _sort.push(namez);
		}
    }
    void SortPrice() {
		double pricen = 0;
		std::string namez = "";
		std::map copprice = male_price;
		while (!copprice.empty())
		{
			pricen = INT_MAX;
			for (const auto& [name, price] : copprice)
			{
				if (pricen >= price) {
					pricen = price;
					namez = name;
				}
			}
			copprice.erase(namez);
			_sort.push(namez);
		}
	}
    void SortQuality() {
		double qualityn = 0;
		std::string namez = "";
		std::map copquality = male_quality;
		while (!copquality.empty())
		{
			qualityn = INT_MAX;
			for (const auto& [name, quality] : copquality)
			{
				if (qualityn >= quality) {
					qualityn = quality;
					namez = name;
				}
			}
			copquality.erase(namez);
			_sort.push(namez);
		}
		
    }
    void Print() {
		Pack* next = this->first->next;
		while (first != nullptr)
		{
			std::cout << first->name << " " << first->index << " " << first->price << " " << first->quality << std::endl;
			first = next;
		};
	}
};

class PostgreSQLConnection {
private:
    PGconn* connection;

public:
    PostgreSQLConnection(const std::string& conninfo) {
        connection = PQconnectdb(conninfo.c_str());

        if (PQstatus(connection) != CONNECTION_OK) {
            std::cerr << "Connection failed: " << PQerrorMessage(connection) << std::endl;
            PQfinish(connection);
            connection = nullptr;
            _connect = false;
        }
        else {
            std::cout << "Connected to database successfully!" << std::endl;
            _connect = true;
        }
    }

    ~PostgreSQLConnection() {
        if (connection) {
            PQfinish(connection);
        }
        _connect = false;
    }

    bool isConnected() const {
        return connection && PQstatus(connection) == CONNECTION_OK;
    }

    PGresult* executeQuery(const std::string& query) {
        if (!isConnected()) {
            std::cerr << "Not connected to database" << std::endl;
            return nullptr;
        }

        PGresult* result = PQexec(connection, query.c_str());

        if (PQresultStatus(result) != PGRES_COMMAND_OK &&
            PQresultStatus(result) != PGRES_TUPLES_OK) {
            std::cerr << "Query failed: " << PQerrorMessage(connection) << std::endl;
            PQclear(result);
            return nullptr;
        }
        
        return result;
    }

    void Print(PGresult* result) {
        if (PQresultStatus(result) == PGRES_TUPLES_OK) {
            int rows = PQntuples(result);
            int cols = PQnfields(result);

            std::cout << "Found " << rows << " rows, " << cols << " columns:" << std::endl;
    
            for (int i = 0; i < cols; i++) {
                std::cout << PQfname(result, i) << "\t";
            }
            std::cout << std::endl;

            for (int i = 0; i < rows; i++) {
                for (int j = 0; j < cols; j++) {
                    std::cout << PQgetvalue(result, i, j) << "\t";
                }
                std::cout << std::endl;
            }
        }
        else {
            std::cout << "Query executed successfully: " << PQcmdTuples(result) << " rows affected" << std::endl;
        }
    }
    int ReturnDay(PGresult* result) {
        return std::stoi(PQgetvalue(result, 0, 3));
    }
};

class Div {
private:
    std::string inputtext = "";
    bool input = false;
    int input2 = 0;
public:
    std::string Key(sf::RenderWindow* window) {

    }
    void Button(std::array<int, 4> xy, sf::RenderWindow* window, std::array<std::uint8_t, 4> color, std::array<std::uint8_t, 4> textcolor, std::string text, int textsize, std::string(*op)(std::string*)) {
        sf::RectangleShape rect(sf::Vector2f(xy[2] - xy[0], xy[3] - xy[1]));
        rect.setPosition(sf::Vector2f(xy[0], xy[1]));
        sf::Vector2i boy = sf::Mouse::getPosition(*window);
        if (boy.x >= xy[0] && boy.x <= xy[2] && boy.y >= xy[1] && boy.y <= xy[3]) {
            if (sf::Mouse::isButtonPressed(sf::Mouse::Button::Left)) {
                rect.setFillColor(sf::Color(color[0] - 20 < 0 ? 0 : color[0] - 20, color[1] - 20 < 0 ? 0 : color[1] - 20, color[2] - 20 < 0 ? 0 : color[2] - 20, color[3]));
                op(&inputtext);
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
            else {
                rect.setFillColor(sf::Color(color[0] + 20 > 255 ? 255 : color[0] + 20, color[1] + 20 > 255 ? 255 : color[1] + 20, color[2] + 20 > 255 ? 255 : color[2] + 20, color[3]));
            }
        }
        else {
            rect.setFillColor(sf::Color(color[0], color[1], color[2], color[3]));
        }
        sf::Text t(_font);
        t.setString(text);
        t.setCharacterSize(textsize);
        int size = xy[2] - xy[0] - t.getGlobalBounds().size.x;
        int size2 = xy[3] - xy[1] - t.getCharacterSize() - t.getLetterSpacing() / (textsize / 5);
        t.setPosition(sf::Vector2f(xy[0] + size / 2, xy[1] + size2 / 2));
        t.setFillColor(sf::Color(textcolor[0], textcolor[1], textcolor[2], textcolor[3]));
        window->draw(rect);
        window->draw(t);
    }
    void Button(std::array<int, 4> xy, sf::RenderWindow* window, std::array<std::uint8_t, 4> color, std::array<std::uint8_t, 4> textcolor, std::string text, int textsize, std::string(*op)(std::string, Lirika*),
        std::string swo, Lirika* lirika) {
        sf::RectangleShape rect(sf::Vector2f(xy[2] - xy[0], xy[3] - xy[1]));
        rect.setPosition(sf::Vector2f(xy[0], xy[1]));
        sf::Vector2i boy = sf::Mouse::getPosition(*window);
        if (boy.x >= xy[0] && boy.x <= xy[2] && boy.y >= xy[1] && boy.y <= xy[3]) {
            if (sf::Mouse::isButtonPressed(sf::Mouse::Button::Left)) {
                rect.setFillColor(sf::Color(color[0] - 20 < 0 ? 0 : color[0] - 20, color[1] - 20 < 0 ? 0 : color[1] - 20, color[2] - 20 < 0 ? 0 : color[2] - 20, color[3]));
                op(swo, lirika);
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
            else {
                rect.setFillColor(sf::Color(color[0] + 20 > 255 ? 255 : color[0] + 20, color[1] + 20 > 255 ? 255 : color[1] + 20, color[2] + 20 > 255 ? 255 : color[2] + 20, color[3]));
            }
        }
        else {
            rect.setFillColor(sf::Color(color[0], color[1], color[2], color[3]));
        }
        sf::Text t(_font);
        t.setString(text);
        t.setCharacterSize(textsize);
        int size = xy[2] - xy[0] - t.getGlobalBounds().size.x;
        int size2 = xy[3] - xy[1] - t.getCharacterSize() - t.getLetterSpacing() / (textsize / 5);
        t.setPosition(sf::Vector2f(xy[0] + size / 2, xy[1] + size2 / 2));
        t.setFillColor(sf::Color(textcolor[0], textcolor[1], textcolor[2], textcolor[3]));
        window->draw(rect);
        window->draw(t);
    }
    void Button(std::array<int, 4> xy, sf::RenderWindow* window, std::array<std::uint8_t, 4> color, std::array<std::uint8_t, 4> textcolor, std::string text, int textsize, 
        std::string(*op)(std::string*, PostgreSQLConnection*, std::string), PostgreSQLConnection* db, std::string log) {
        sf::RectangleShape rect(sf::Vector2f(xy[2] - xy[0], xy[3] - xy[1]));
        rect.setPosition(sf::Vector2f(xy[0], xy[1]));
        sf::Vector2i boy = sf::Mouse::getPosition(*window);
        if (boy.x >= xy[0] && boy.x <= xy[2] && boy.y >= xy[1] && boy.y <= xy[3]) {
            if (sf::Mouse::isButtonPressed(sf::Mouse::Button::Left)) {
                rect.setFillColor(sf::Color(color[0] - 20 < 0 ? 0 : color[0] - 20, color[1] - 20 < 0 ? 0 : color[1] - 20, color[2] - 20 < 0 ? 0 : color[2] - 20, color[3]));
                op(&inputtext, db, log);
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
            else {
                rect.setFillColor(sf::Color(color[0] + 20 > 255 ? 255 : color[0] + 20, color[1] + 20 > 255 ? 255 : color[1] + 20, color[2] + 20 > 255 ? 255 : color[2] + 20, color[3]));
            }
        }
        else {
            rect.setFillColor(sf::Color(color[0], color[1], color[2], color[3]));
        }
        sf::Text t(_font);
        t.setString(text);
        t.setCharacterSize(textsize);
        int size = xy[2] - xy[0] - t.getGlobalBounds().size.x;
        int size2 = xy[3] - xy[1] - t.getCharacterSize() - t.getLetterSpacing() / (textsize / 5);
        t.setPosition(sf::Vector2f(xy[0] + size / 2, xy[1] + size2 / 2));
        t.setFillColor(sf::Color(textcolor[0], textcolor[1], textcolor[2], textcolor[3]));
        window->draw(rect);
        window->draw(t);
    }
    void Button(std::array<int, 4> xy, sf::RenderWindow* window, std::array<std::uint8_t, 4> color, std::array<std::uint8_t, 4> textcolor, std::string text, int textsize, std::string(*op)(std::string*, Lirika*), 
        Lirika* lirika) {
        sf::RectangleShape rect(sf::Vector2f(xy[2] - xy[0], xy[3] - xy[1]));
        rect.setPosition(sf::Vector2f(xy[0], xy[1]));
        sf::Vector2i boy = sf::Mouse::getPosition(*window);
        if (boy.x >= xy[0] && boy.x <= xy[2] && boy.y >= xy[1] && boy.y <= xy[3]) {
            if (sf::Mouse::isButtonPressed(sf::Mouse::Button::Left)) {
                rect.setFillColor(sf::Color(color[0] - 20 < 0 ? 0 : color[0] - 20, color[1] - 20 < 0 ? 0 : color[1] - 20, color[2] - 20 < 0 ? 0 : color[2] - 20, color[3]));
                op(&inputtext, lirika);
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
            else {
                rect.setFillColor(sf::Color(color[0] + 20 > 255 ? 255 : color[0] + 20, color[1] + 20 > 255 ? 255 : color[1] + 20, color[2] + 20 > 255 ? 255 : color[2] + 20, color[3]));
            }
        }
        else {
            rect.setFillColor(sf::Color(color[0], color[1], color[2], color[3]));
        }
        sf::Text t(_font);
        t.setString(text);
        t.setCharacterSize(textsize);
        int size = xy[2] - xy[0] - t.getGlobalBounds().size.x;
        int size2 = xy[3] - xy[1] - t.getCharacterSize() - t.getLetterSpacing() / (textsize / 5);
        t.setPosition(sf::Vector2f(xy[0] + size / 2, xy[1] + size2 / 2));
        t.setFillColor(sf::Color(textcolor[0], textcolor[1], textcolor[2], textcolor[3]));
        window->draw(rect);
        window->draw(t);
    }
    void Button(std::array<int, 4> xy, sf::RenderWindow* window, std::array<std::uint8_t, 4> color, std::array<std::uint8_t, 4> textcolor, std::string text, int textsize,
        std::string(*op)(std::string*, PostgreSQLConnection*, Seller*), PostgreSQLConnection* db, Seller* seller) {
        sf::RectangleShape rect(sf::Vector2f(xy[2] - xy[0], xy[3] - xy[1]));
        rect.setPosition(sf::Vector2f(xy[0], xy[1]));
        sf::Vector2i boy = sf::Mouse::getPosition(*window);
        if (boy.x >= xy[0] && boy.x <= xy[2] && boy.y >= xy[1] && boy.y <= xy[3]) {
            if (sf::Mouse::isButtonPressed(sf::Mouse::Button::Left)) {
                rect.setFillColor(sf::Color(color[0] - 20 < 0 ? 0 : color[0] - 20, color[1] - 20 < 0 ? 0 : color[1] - 20, color[2] - 20 < 0 ? 0 : color[2] - 20, color[3]));
                op(&inputtext, db, seller);
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
            else {
                rect.setFillColor(sf::Color(color[0] + 20 > 255 ? 255 : color[0] + 20, color[1] + 20 > 255 ? 255 : color[1] + 20, color[2] + 20 > 255 ? 255 : color[2] + 20, color[3]));
            }
        }
        else {
            rect.setFillColor(sf::Color(color[0], color[1], color[2], color[3]));
        }
        sf::Text t(_font);
        t.setString(text);
        t.setCharacterSize(textsize);
        int size = xy[2] - xy[0] - t.getGlobalBounds().size.x;
        int size2 = xy[3] - xy[1] - t.getCharacterSize() - t.getLetterSpacing() / (textsize / 5);
        t.setPosition(sf::Vector2f(xy[0] + size / 2, xy[1] + size2 / 2));
        t.setFillColor(sf::Color(textcolor[0], textcolor[1], textcolor[2], textcolor[3]));
        window->draw(rect);
        window->draw(t);
    }
    void Button(std::array<int, 4> xy, sf::RenderWindow* window, std::array<std::uint8_t, 4> color, std::array<std::uint8_t, 4> textcolor, std::string text, int textsize, 
        std::string(*op)(std::string, Buffer*, int), std::string swo, Buffer* lirika, int index) {
        sf::RectangleShape rect(sf::Vector2f(xy[2] - xy[0], xy[3] - xy[1]));
        rect.setPosition(sf::Vector2f(xy[0], xy[1]));
        sf::Vector2i boy = sf::Mouse::getPosition(*window);
        if (boy.x >= xy[0] && boy.x <= xy[2] && boy.y >= xy[1] && boy.y <= xy[3]) {
            if (sf::Mouse::isButtonPressed(sf::Mouse::Button::Left)) {
                rect.setFillColor(sf::Color(color[0] - 20 < 0 ? 0 : color[0] - 20, color[1] - 20 < 0 ? 0 : color[1] - 20, color[2] - 20 < 0 ? 0 : color[2] - 20, color[3]));
                op(swo, lirika, index);
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
            else {
                rect.setFillColor(sf::Color(color[0] + 20 > 255 ? 255 : color[0] + 20, color[1] + 20 > 255 ? 255 : color[1] + 20, color[2] + 20 > 255 ? 255 : color[2] + 20, color[3]));
            }
        }
        else {
            rect.setFillColor(sf::Color(color[0], color[1], color[2], color[3]));
        }
        sf::Text t(_font);
        t.setString(text);
        t.setCharacterSize(textsize);
        int size = xy[2] - xy[0] - t.getGlobalBounds().size.x;
        int size2 = xy[3] - xy[1] - t.getCharacterSize() - t.getLetterSpacing() / (textsize / 5);
        t.setPosition(sf::Vector2f(xy[0] + size / 2, xy[1] + size2 / 2));
        t.setFillColor(sf::Color(textcolor[0], textcolor[1], textcolor[2], textcolor[3]));
        window->draw(rect);
        window->draw(t);
    }
    void Button(std::array<int, 4> xy, sf::RenderWindow* window, std::array<std::uint8_t, 4> color, std::array<std::uint8_t, 4> textcolor, std::string text, int textsize,
        std::string(*op)(std::string*, PostgreSQLConnection*, Buffer*, Seller*), PostgreSQLConnection* db, Buffer* seller, Seller* sellers) {
        sf::RectangleShape rect(sf::Vector2f(xy[2] - xy[0], xy[3] - xy[1]));
        rect.setPosition(sf::Vector2f(xy[0], xy[1]));
        sf::Vector2i boy = sf::Mouse::getPosition(*window);
        if (boy.x >= xy[0] && boy.x <= xy[2] && boy.y >= xy[1] && boy.y <= xy[3]) {
            if (sf::Mouse::isButtonPressed(sf::Mouse::Button::Left)) {
                rect.setFillColor(sf::Color(color[0] - 20 < 0 ? 0 : color[0] - 20, color[1] - 20 < 0 ? 0 : color[1] - 20, color[2] - 20 < 0 ? 0 : color[2] - 20, color[3]));
                op(&inputtext, db, seller, sellers);
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
            else {
                rect.setFillColor(sf::Color(color[0] + 20 > 255 ? 255 : color[0] + 20, color[1] + 20 > 255 ? 255 : color[1] + 20, color[2] + 20 > 255 ? 255 : color[2] + 20, color[3]));
            }
        }
        else {
            rect.setFillColor(sf::Color(color[0], color[1], color[2], color[3]));
        }
        sf::Text t(_font);
        t.setString(text);
        t.setCharacterSize(textsize);
        int size = xy[2] - xy[0] - t.getGlobalBounds().size.x;
        int size2 = xy[3] - xy[1] - t.getCharacterSize() - t.getLetterSpacing() / (textsize / 5);
        t.setPosition(sf::Vector2f(xy[0] + size / 2, xy[1] + size2 / 2));
        t.setFillColor(sf::Color(textcolor[0], textcolor[1], textcolor[2], textcolor[3]));
        window->draw(rect);
        window->draw(t);
    }
    std::string Input(std::array<int, 4> xy, sf::RenderWindow* window, std::array<std::uint8_t, 4> color, std::array<std::uint8_t, 4> textcolor, std::string* text,
        int textsize, bool password = false, bool numbers = false) {
        sf::RectangleShape rect(sf::Vector2f(xy[2] - xy[0], xy[3] - xy[1]));
        rect.setPosition(sf::Vector2f(xy[0], xy[1]));
        rect.setFillColor(sf::Color(255 - color[0], 255 - color[1], 255 - color[2], color[3]));
        sf::RectangleShape rect2(sf::Vector2f(xy[2] - xy[0] - 2, xy[3] - xy[1] - 2));
        rect2.setPosition(sf::Vector2f(xy[0] + 1, xy[1] + 1));
        rect2.setFillColor(sf::Color(color[0], color[1], color[2], color[3]));
        window->draw(rect);
        window->draw(rect2);
        sf::Vector2i boy = sf::Mouse::getPosition(*window);
        if (boy.x >= xy[0] && boy.x <= xy[2] && boy.y >= xy[1] && boy.y <= xy[3]) {
            if (sf::Mouse::isButtonPressed(sf::Mouse::Button::Left) and (input or _input[_state])) {
                input = !input;
                _input[_state] = !_input[_state];
                *text = "";
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
        }
        std::string zov = "";
        if (this->input) {
            input2 = (input2 + 1) % 60;
            if (input2 < 30) zov = "|";
            else zov = "";
            if (*text == "Back" or *text == "Del") inputtext = inputtext.substr(0, inputtext.length() - 1);
            else if (*text == "Enter") {input = !input; _input[_state] = !_input[_state];}
            else if(*text == "Esc");
            else {
                if (!numbers) inputtext += *text;
                else {
                    try {
                        std::stoi(*text);
                        inputtext += *text;
                    }
                    catch (...) {
                        if (*text == "." || *text == ",") inputtext += ".";
                    }
                }
            }
            *text = "";
        }
        else input2 = 0;
        std::string txt;
        sf::Text t(_font);
        int count = 0;
        do {
            txt = password ? std::string(inputtext.length() - count, '*') : inputtext.substr(count, inputtext.length());
            t.setString(txt + zov);
            t.setCharacterSize(textsize);
            if (t.getGlobalBounds().size.x > xy[2] - xy[0] - 2 - (textsize / 10)) count++;
        } while (t.getGlobalBounds().size.x > xy[2] - xy[0] - 2 - (textsize / 10));
        int size2 = xy[3] - xy[1] - t.getCharacterSize() - t.getLetterSpacing() / 6;
        t.setPosition(sf::Vector2f(xy[0] + textsize / 10, xy[1] + size2 / 2));
        t.setFillColor(sf::Color(textcolor[0], textcolor[1], textcolor[2], textcolor[3]));
        window->draw(t);
        return inputtext;
    }
};
std::string unicode(char32_t unicode) {
    if (unicode < 128)
    {
        if (unicode == 13 || unicode == 10)
        {
            return "Enter";
        }
        else if (unicode == 27)
        {
            return "Esc";
        }
        else if (unicode == 8)
        {
            return "Back";
        }
        else if (unicode == 127)
        {
            return "Del";
        }
        else if (unicode >= 32)
        {
            return sf::String(unicode);
        }
        else
		{
			return "";
		}
	}
	else
	{
		return "";
    }
}

std::string wstring_to_utf8(const std::wstring& wstr) {
    std::wstring_convert<std::codecvt_utf8<wchar_t>> converter;
    return converter.to_bytes(wstr);
}


std::wstring utf8_to_wstring(const std::string& str) {
    std::wstring_convert<std::codecvt_utf8<wchar_t>> converter;
    return converter.from_bytes(str);
}

void que_ue() {
    std::queue<std::string> filter;
    std::queue<std::string> sort = _sort;
    std::queue<std::string> sorted;
    std::string s = "";
    while (!sort.empty()) {
        filter = _filter;
        s = sort.front();
        sort.pop();
		while (!filter.empty()) {
			if (s == filter.front()) {
				sorted.push(s);
                break;
			}
			else {
				filter.pop();
			}
		}
    }
    _sort = sorted;
}

std::string buy(std::string name, Lirika* lirika);
bool image(std::wstring voz, sf::RenderWindow* window, int w, int h, sf::Vector2f xy);
void cell_func1(sf::RenderWindow* window, sf::Color maincolor, std::map<std::string, int> count, std::map<std::string, double> mean_quality, std::map<std::string, double> mean_price, Lirika* lirika, 
    Div* fil, std::string name, int i, std::string(*op)(std::string, Lirika*) = buy) {
    int x = 350 + (i % 6) % 3 * 250;
    int y = 150 + (i % 6) / 3 * 350;
    sf::RectangleShape cell(sf::Vector2f(200, 300));
    cell.setFillColor(maincolor);
    cell.setPosition(sf::Vector2f(x, y));
    sf::RectangleShape cell2(sf::Vector2f(196, 296));
    cell2.setFillColor(sf::Color(255, 255, 255));
    cell2.setPosition(sf::Vector2f(x + 2, y + 2));
    sf::Text t1(_font);
    t1.setString(name);
    t1.setCharacterSize(18);
    int size = 200 - 4 - t1.getGlobalBounds().size.x;
    int size2 = 30 - 2 - t1.getCharacterSize() - t1.getLetterSpacing() / (18 / 5);
    t1.setPosition(sf::Vector2f(x + size / 2, y + 200 + 2 + size2 / 2));
    t1.setFillColor(sf::Color(0, 0, 0, 255));
    sf::Text t2(_font);
    t2.setString("quality: " + std::to_string(mean_quality[name]).substr(0, 4));
    t2.setCharacterSize(18);
    size = 110 - 4 - t2.getGlobalBounds().size.x;
    size2 = 30 - 2 - t2.getCharacterSize() - t2.getLetterSpacing() / (18 / 5);
    t2.setPosition(sf::Vector2f(x + size / 2, y + 230 + 2 + size2 / 2));
    t2.setFillColor(sf::Color(0, 0, 0, 255));
    sf::Text t3(_font);
    t3.setString("price: " + std::to_string(mean_price[name]).substr(0, 4));
    t3.setCharacterSize(18);
    size = 100 - 4 - t3.getGlobalBounds().size.x;
    size2 = 30 - 2 - t3.getCharacterSize() - t3.getLetterSpacing() / (18 / 5);
    t3.setPosition(sf::Vector2f(x + size / 2, y + 260 + 2 + size2 / 2));
    t3.setFillColor(sf::Color(0, 0, 0, 255));
    window->draw(cell);
    window->draw(cell2);
    window->draw(t1);
    window->draw(t2);
    window->draw(t3);
    image(_wpath + L"\\lir.png", window, 196, 196, sf::Vector2f(x + 2, y + 2));
    fil->Button({ x + 110, y + 230, x + 190, y + 290 }, window, { 0, 235, 235, 255 }, { 0, 0, 0, 255 }, "buy", 30, op, name, lirika);
}

void cell_func(sf::RenderWindow* window, sf::Color maincolor, std::map<std::string, int> count, std::map<std::string, double> mean_quality, std::map<std::string, double> mean_price, Lirika* lirika, Div* fil) {
    int i = -1;
    if (!_isfilter) {
        if (!_issorted) {
            for (const auto& [name, zvz] : count) {
                i++;
                if (i > 5 + _cellmn) {
                    break;
                };
                if (i < _cellmn) continue;
                cell_func1(window, maincolor, count, mean_quality, mean_price, lirika, fil, name, i);
            }
        }
        else {
            std::queue<std::string> tmp = _sort;
            while (!tmp.empty()) {
                std::string name = tmp.front();
                tmp.pop();
                i++;
                if (i > 5 + _cellmn) {
                    break;
                };
                if (i < _cellmn) continue;
                cell_func1(window, maincolor, count, mean_quality, mean_price, lirika, fil, name, i);
            };
        }
    }
    else {
        std::queue<std::string> tmp;
        if (!_issorted) {
            tmp = _filter;
        }
        else {
            que_ue();
			tmp = _sort;
        }
        while (!tmp.empty()) {
            
			std::string name = tmp.front();
            tmp.pop();
            i++;
            if (i > 5 + _cellmn) {
                break;
            };
            if (i < _cellmn) continue;
            cell_func1(window, maincolor, count, mean_quality, mean_price, lirika, fil, name, i);
        };
    }
}
void cell_func1_seller(sf::RenderWindow* window, sf::Color maincolor, std::wstring path, std::map<std::string, int> count, int summ, Buffer* buf,
    Div* fil, std::string name, int i, std::string(*op)(std::string, Buffer*, int)) {
    int x = 350 + (i % 6) % 3 * 250;
    int y = 150 + (i % 6) / 3 * 350;
    sf::RectangleShape cell(sf::Vector2f(200, 300));
    cell.setFillColor(maincolor);
    cell.setPosition(sf::Vector2f(x, y));
    sf::RectangleShape cell2(sf::Vector2f(196, 296));
    cell2.setFillColor(sf::Color(255, 255, 255));
    cell2.setPosition(sf::Vector2f(x + 2, y + 2));
    sf::Text t1(_font);
    t1.setString(name);
    t1.setCharacterSize(18);
    int size = 200 - 4 - t1.getGlobalBounds().size.x;
    int size2 = 30 - 2 - t1.getCharacterSize() - t1.getLetterSpacing() / (18 / 5);
    t1.setPosition(sf::Vector2f(x + size / 2, y + 200 + 2 + size2 / 2));
    t1.setFillColor(sf::Color(0, 0, 0, 255));
    sf::Text t2(_font);
    t2.setString("count: " + std::to_string(summ));
    t2.setCharacterSize(18);
    size = 110 - 4 - t2.getGlobalBounds().size.x;
    size2 = 30 - 2 - t2.getCharacterSize() - t2.getLetterSpacing() / (18 / 5);
    t2.setPosition(sf::Vector2f(x + size / 2, y + 230 + 2 + size2 / 2));
    t2.setFillColor(sf::Color(0, 0, 0, 255));
    window->draw(cell);
    window->draw(cell2);
    window->draw(t1);
    window->draw(t2);
    image(path, window, 196, 196, sf::Vector2f(x + 2, y + 2));
    fil->Button({ x + 110, y + 230, x + 190, y + 290 }, window, { 0, 235, 235, 255 }, { 0, 0, 0, 255 }, "buy", 30, op, name, buf, i);
}
std::string req(std::string name, Buffer* buf, int index);
void cell_func_seller(sf::RenderWindow* window, sf::Color maincolor, Buffer* buf, Div* fil, std::string(*req)(std::string, Buffer*, int)) {
    Request* tmp = buf->GetFirst();
    int i = -1;
    int summ = 0;
    while (tmp != nullptr) {
        i++;
        if (i > 5 + _cellmn) {
            break;
        };
        if (i < _cellmn) { tmp = tmp->next; continue; }
        for (const auto& [name, zvz] : tmp->map) {
			summ += zvz;
		}
        cell_func1_seller(window, maincolor, tmp->path, tmp->map, summ, buf, fil, tmp->type, i, req);
        tmp = tmp->next;
        summ = 0;
    }
}
std::string search(std::string *text, Lirika* lirika) {
    double abaudna = 0;
    double buffer = -1;
    std::string bufname = "";
    int priority = 0;
    for (const auto& m : *text) {
        int z = static_cast<int>(m);
        if (z >= 48 && z <= 57) {
            abaudna = std::stod(text->erase(0, static_cast<int>(abaudna)));
            if (abaudna < 1) {
                for (const auto& [name, quality] : lirika->GetMeanQuality()) {
                    if (buffer == -1) {
                        try {
                            buffer = quality;
                            bufname = name;
                        }
                        catch (std::exception& e) {
                            continue;
                        }
                    }
                    try {
                        if (std::fabs(abaudna - quality) < std::fabs(abaudna - buffer)) {
                            buffer = quality;
                            bufname = name;
                        }
                    }
                    catch (std::exception& e) {
                        continue;
                    }
                }
                if (buffer != -1) {
                    _buffercell = lirika->Buy(bufname);
                    _state = 1;
                    _error = "";
                }
                return *text;
            }
            else {
                if (text->size() > 10) {
                    priority = 5;
                }

                for (const auto& [name, price] : lirika->GetMeanPrice()) {
                    if (buffer == -1) {
                        try {
                            buffer = std::stod(name);
                            bufname = name;
                        }
                        catch (std::exception& e) {
                            continue;
                        }
                    }
                    try {
                        if (std::fabs(abaudna - std::stod(name)) < std::fabs(abaudna - buffer)) {
							buffer = std::stod(name);
                            bufname = name;
                        }
                        if (std::fabs(abaudna - price) + priority < std::fabs(abaudna - buffer)) {
                            buffer = price;
                            bufname = name;
                        }
                    }
                    catch (std::exception& e) {
                        continue;
                    }
                }
                if (buffer != -1) {
                    _buffercell = lirika->Buy(bufname);
                    _state = 1;
                    _error = "";
                }
                return *text;
            }
            
        }
        abaudna++;
	}
    *text = "Nothing";
    return *text;
}
std::string filter(std::string *text) {
    _state = 2;
    _error = "";
    return *text;
}
std::string buy(std::string name, Lirika* lirika) {
    _state = 1;
    _error = "";
    _buffercell = lirika->Buy(name);
    return name;
}
std::string next(std::string *text) {
    _cellmn += 6;
    return *text;
}
std::string back(std::string* text) {
    _cellmn -= 6;
    return *text;
}
std::string order(std::string* text) {
    try {
        int count = std::stoi(*text);
        _error = "";
        if (count > std::stoi(_buffercell[1])) { _error = "Not enough products!"; throw std::runtime_error("Not enough products!"); }
        else _cart[_buffercell[0]] = { std::to_string(count), _buffercell[2].substr(0, 4) };
        _state = 0;
        _error = "";
        *text = "";
        return *text;
    }
    catch (std::exception ex) {
		if (_error == "") _error = "Enter number only!";
        std::runtime_error("Enter number only!");
        std::cout << ex.what() << std::endl;
        return *text;
	}
}
std::string delbuyorder(std::string name, Lirika* lirika) {
    _cartdel.push(name);
	return name;
}
std::string recipe(std::string* text) {
    OPENFILENAME ofn;
    wchar_t fileName[MAX_PATH] = L"";
    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.lpstrFilter = L"All Files\0*.*\0Image Files\0*.png\0";
    ofn.lpstrFile = fileName;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    ofn.lpstrDefExt = L"png";
    ofn.lpstrInitialDir = NULL;
    GetOpenFileName(&ofn);
    std::wstring path = fileName;
    *text = wstring_to_utf8(path);
    return *text;
}
std::string buyorder(std::string* text, PostgreSQLConnection* db, std::string log) {
    if (_cart.size() == 0) { _error = "Cart is empty!"; return *text; }
    if (log == "") { _error = "Enter your address!"; return *text; }
    std::string query = *text + ";" + log + ";";
    sf::Texture texture;
    if (!texture.loadFromFile(utf8_to_wstring(*text))) { _error = "Image not found!"; return *text; }
    for (const auto& [name, pair] : _cart) {
        query += name + ";" + pair.first + ";";
    }
    _cart.clear();
    _error = "";
    *text = "";
    std::string q2 = "CALL Buffer.request('Buy', '" + query + "')";
    time_t seconds = time(NULL);
    tm* now = localtime(&seconds);
    std::ofstream out(_wpath + L"\\cookies.txt", std::ios::app);
    out << query << ";" << now->tm_mday << "." << now->tm_mon + 1 << "." << now->tm_year + 1900 << " " << now->tm_hour << ":" << now->tm_min << ":" << now->tm_sec << std::endl;
    out.close();
    db->executeQuery(q2);
    return *text;
}
std::string resetfilter(std::string* text, Lirika* lirika) {
    while (!_filter.empty())
        _filter.pop();
    _state = 0;
    _error = "";
    _isfilter = false;
    return *text;
}
std::string resetsort(std::string* text, Lirika* lirika) {
    while (!_sort.empty())
        _sort.pop();
    _state = 0;
    _error = "";
    _issorted = false;
    return *text;
}
void filt() {
    _isfilter = true;
    _cellmn = 0;
    _state = 0;
    _error = "";
}
std::string filtcount(std::string* text, Lirika* lirika) {
    try {
        resetfilter(text, lirika);
        int count = std::stoi(*text);
        lirika->FiltCount(count, '>');
        filt();
        return *text;
    }
    catch (std::exception ex) {
		_error = "Enter numbers!";
		return *text;
	}
}
std::string filtcount2(std::string* text, Lirika* lirika) {
    try {
        resetfilter(text, lirika);
        int count = std::stoi(*text);
        lirika->FiltCount(count, '<');
        filt();
        return *text;
    }
    catch (std::exception ex) {
        _error = "Enter numbers!";
        return *text;
    }
}
std::string filtprice(std::string* text, Lirika* lirika) {
    try {
        resetfilter(text, lirika);
        double price = std::stod(*text);
        lirika->FiltPrice(price, '>');
        filt();
        return *text;
    }
    catch (std::exception ex) {
        _error = "Enter numbers!";
        return *text;
    }
}
std::string filtprice2(std::string* text, Lirika* lirika) {
    try {
        resetfilter(text, lirika);
		double price = std::stod(*text);
		lirika->FiltPrice(price, '<');
        filt();
		return *text;
	}
	catch (std::exception ex) {
		_error = "Enter numbers!";
		return *text;
	}
}
std::string filtquality(std::string* text, Lirika* lirika) {
	try {
        resetfilter(text, lirika);
		double quality = std::stod(*text);
		lirika->FiltQuality(quality, '>');
        filt();
		return *text;
	}
	catch (std::exception ex) {
		_error = "Enter numbers!";
		return *text;
	}
}
std::string filtquality2(std::string* text, Lirika* lirika) {
    try {
        resetfilter(text, lirika);
		double quality = std::stod(*text);
		lirika->FiltQuality(quality, '<');
        filt();
		return *text;
	}
	catch (std::exception ex) {
		_error = "Enter numbers!";
		return *text;
	}
}
std::string reset(std::string* text, Lirika* lirika) {
    while (!_filter.empty())
        _filter.pop();
    while (!_sort.empty())
        _sort.pop();
    _state = 0;
    _error = "";
    _issorted = false;
    _isfilter = false;
    return *text;
}

void sort() {
    _state = 0;
    _error = "";
    _issorted = true;
}
std::string sortcount(std::string* text, Lirika* lirika) {
    resetsort(text, lirika);
    lirika->SortCount();
    sort();
    return *text;
}
std::string sortprice(std::string* text, Lirika* lirika) {
    resetsort(text, lirika);
    lirika->SortPrice();
    sort();
    return *text;
}
std::string sortquality(std::string* text, Lirika* lirika) {
    resetsort(text, lirika);
    lirika->SortQuality();
    sort();
    return *text;
}
std::string logining(std::string* text) {
    _state = 3;
    _error = "";
    return *text;
}

std::string func_login(std::string* text, PostgreSQLConnection* db, std::string log) {
    _error = "";
    _logtry = true;
    _sql = "host = localhost port = 5433 dbname = Apteka_Lirika user = " + log + " password = " + *text;
    return *text;
}

std::string profile(std::string* text) {
    _state = 5;
    _error = "";
    return *text;
}

std::string func_nick(std::string* text, PostgreSQLConnection* db, Seller* seller) {
    if (*text == "") {
        _error = "Field is empty!";
        return *text;
    }
    _error = "";
    db->executeQuery("UPDATE Employees.sellers SET fio = \'" + escapeString(*text) + "\'");
    seller->nick = escapeString(*text);
    return *text;
}

std::string func_doc(std::string* text, PostgreSQLConnection* db, Seller* seller) {
    if (*text == "") {
        _error = "Field is empty!";
        return *text;
    }
    _error = "";
    db->executeQuery("UPDATE Employees.sellers SET passport = \'" + escapeString(*text) + "\'");
    seller->pass = escapeString(*text);
    return *text;
}
std::string req(std::string name, Buffer* elem, int index) {
    _orderseller.clear();
    Request* req = elem->GetRequesr(index);
    _orderindx = index;
    for (const auto& [name1, elem1] : req->map) { 
        _orderseller[name1] = 0;
    }
    _error = "";
    _state = 6;
    return name;
}
std::string searchrb(std::string* text, PostgreSQLConnection* db, Seller* seller) {
    try {
        if (*text == "") {
            _sellersearch = "";
            _error = "";
            _lirrest = true;
			return *text;
		}
        int abaudna = std::stoi(*text);
        _error = "";
        int buffer = -1;
        std::string bufname = "";
        Lirika* lirika = new Lirika(db->executeQuery(_sellerlirika));
        for (const auto& [name, price] : lirika->GetMeanPrice()) {
            try {
                if (std::fabs(abaudna - std::stod(name)) < std::fabs(abaudna - buffer)) {
                    buffer = std::stoi(name);
                    bufname = name;
                }
                if (std::fabs(abaudna - price)  < std::fabs(abaudna - buffer)) {
                    buffer = price;
                    bufname = name;
                }
            }
            catch (std::exception& e) {
                continue;
            }
        }
        bufname = escapeString(bufname);
        _sellersearch = " AND pack = '" + bufname + "'";
        _lirrest = true;
    }
    catch (std::exception ex) {
        _sellersearch = "";
        _error = "Enter only numbers!";
    }
    return *text;
}
std::string filterrb(std::string* text) {
    _state = 7;
    _error = "";
    return *text;
}

std::string addrb(std::string text, Lirika* lirika) {
    int index = std::stoi(text);
    text = text.substr(std::to_string(index).size() + 1);
    _selleradd[index] = text;
    _orderseller[text]++;
    return text;
}
void clear_ord() {
    _orderseller.clear();
    _selleradd.clear();
    _orderindx = -1;
    _error = "";
    _state = 4;
    _bufrest = true;
}
std::string accept_order(std::string* text, PostgreSQLConnection* db, Buffer* buf, Seller* seller){
    Request* req = buf->GetRequesr(_orderindx);
    for (const auto& [name, count] : _orderseller) {
        if (_orderseller[name] - req->map[name] != 0) {
            _error = "Order not satisfied!";
            return *text;
		}
    }
    std::string sql = "";
    for (const auto& [name, count] : _selleradd) {
        sql += std::to_string(name) + ",";
	}
    sql = sql.substr(0, sql.size() - 1);
    db->executeQuery("CALL Products.check(ARRAY[" + sql + "], " + seller->index + ", '" + wstring_to_utf8(req->path) + "')");
	db->executeQuery("DELETE FROM Buffer.request WHERE id = " + std::to_string(req->index));
    clear_ord();
    return *text;
}
std::string reject_order(std::string* text, PostgreSQLConnection* db, Buffer* buf, Seller* seller) {
    std::string inx = std::to_string(buf->GetRequesr(_orderindx)->index);
    db->executeQuery("DELETE FROM Buffer.request WHERE id = " + inx);
    clear_ord();
    return *text;
}
std::string reset_order(std::string* text) {
    for (auto& [name, count] : _orderseller) {
		_orderseller[name] = 0;
	}
    _selleradd.clear();
    return *text;
}
void filts() {
    _isfiltersel = true;
    _state = 6;
    _error = "";
}
std::string filtprices1(std::string* text, Lirika* lirika) {
    try {
        double price = std::stod(*text);
        _filtersel += " AND price > CAST(" + std::to_string(price) + " AS money)";
        filts();
        return *text;
    }
    catch (std::exception ex) {
        _error = "Enter numbers!";
        return *text;
    }
}
std::string filtprices2(std::string* text, Lirika* lirika) {
    try {
        double price = std::stod(*text);
        _filtersel += " AND price < CAST(" + std::to_string(price) + " AS money)";
        filts();
        return *text;
    }
    catch (std::exception ex) {
        _error = "Enter numbers!";
        return *text;
    }
}
std::string filtqualitys1(std::string* text, Lirika* lirika) {
    try {
        double quality = std::stod(*text);
        _filtersel += " AND quality > " + std::to_string(quality);
        filts();
        return *text;
    }
    catch (std::exception ex) {
        _error = "Enter numbers!";
        return *text;
    }
}
std::string filtqualitys2(std::string* text, Lirika* lirika) {
    try {
        double quality = std::stod(*text);
        _filtersel += " AND quality < " + std::to_string(quality);
        filts();
        return *text;
    }
    catch (std::exception ex) {
        _error = "Enter numbers!";
        return *text;
    }
    return *text;
}
std::string resets(std::string* text, Lirika* lirika) {
    filts();
    _sellersearch = "";
    _filtersel = "";
    _sortsel = "";
    return *text;
}
std::string sortprices1(std::string* text, Lirika* lirika) {
    try {
        _sortsel = " ORDER BY price DESC";
        filts();
        return *text;
    }
    catch (std::exception ex) {
        _error = "Enter numbers!";
        return *text;
    }
}
std::string sortprices2(std::string* text, Lirika* lirika) {
    try {
        _sortsel = " ORDER BY price ASC";
        filts();
        return *text;
    }
    catch (std::exception ex) {
        _error = "Enter numbers!";
        return *text;
    }
}
std::string sortqualitys1(std::string* text, Lirika* lirika) {
    try {
        _sortsel = " ORDER BY quality DESC";
        filts();
        return *text;
    }
    catch (std::exception ex) {
        _error = "Enter numbers!";
        return *text;
    }
}
std::string sortqualitys2(std::string* text, Lirika* lirika) {
    try {
        _sortsel = " ORDER BY quality ASC";
        filts();
        return *text;
    }
    catch (std::exception ex) {
        _error = "Enter numbers!";
        return *text;
    }
}

std::string insertlirika(std::string* text, PostgreSQLConnection* db, std::string zov) {
    if (_tryadd == "") {
        db->executeQuery(zov);
    }
    _error = _tryadd;
	return *text;

}
void cookies(PostgreSQLConnection* db = nullptr);
std::string myorders(std::string* text, PostgreSQLConnection* db, std::string zov) {
    _state = 8;
    _error = "";
    cookies(db);
    return *text;
}

std::string deletemyorders(std::string* text, PostgreSQLConnection* db, std::string zov) {
    std::string boss = zov.substr(0, zov.find_last_of(";"));
    db->executeQuery("DELETE FROM Buffer.request WHERE file = '" + boss + "'");
    std::ofstream out;
    out.open(_wpath + L"\\cookies.txt");
    out << "";
    out.close();
    out.open(_wpath + L"\\cookies.txt", std::ios::app);
    while (!_cookies.empty()) {
        if (_cookies.front() != zov) {
			out << _cookies.front() << std::endl;
		}
		_cookies.pop();
    }
    out.close();
    cookies();
    return *text;

}

bool image(std::wstring voz, sf::RenderWindow* window, int w, int h, sf::Vector2f xy) {
    sf::Texture texture;
    if (!texture.loadFromFile(voz)) {
        return 0;
    }
    sf::Sprite sprite(texture);
    sf::FloatRect bounds = sprite.getLocalBounds();
    float scaleX = w / bounds.size.x;
    float scaleY = h / bounds.size.y;

    sprite.setScale({ scaleX, scaleY });
    sprite.setPosition(xy);
    window->draw(sprite);
    return 1;
}
void ochish() {
    std::ofstream out;
    out.open(_wpath + L"\\cookies.txt");
    out << "";
    out.close();
    out.open(_wpath + L"\\cookies.txt", std::ios::app);
    std::queue<std::string> boss = _cookies;
    while (!boss.empty()) {
        out << boss.front() << std::endl;
        boss.pop();
    }
    out.close();
}
void cookies(PostgreSQLConnection* db) {
    std::ifstream in(_wpath + L"\\cookies.txt");
    while (!_cookies.empty()) { _cookies.pop(); }
    std::string line;
    while (std::getline(in, line))
    {
        if (db != nullptr)
        {
            if (PQntuples(db->executeQuery("SELECT * FROM Buffer.request WHERE file = '" + line.substr(0, line.find_last_of(";")) + "'")))
            {
                _cookies.push(line);
            }
        }
        else {
            _cookies.push(line);
        }
    }
    in.close();
    if (db != nullptr)
    {
        ochish();
    }
}

int main()
{
    SetConsoleCP(1251);
    SetConsoleOutputCP(1251);
    WCHAR path[120];
    DWORD size = GetModuleFileNameW(NULL, path, 120);
    _wpath = path;
    _wpath = _wpath.substr(0, _wpath.find_last_of(L'\\')) + L"\\Images";
    int fps = 0;
    PostgreSQLConnection* db = new PostgreSQLConnection(_sql);
    Lirika* lirika = new Lirika(db->executeQuery("SELECT * FROM Products.lirika"));
    Seller* seller = new Seller();
    Buffer* buf = new Buffer();
    cookies();
    //lirika->Print();
    sf::RenderWindow window(sf::VideoMode({ 1400, 850 }), "Lirika", sf::Style::Titlebar | sf::Style::Close, sf::State::Windowed);
    window.setFramerateLimit(60);
    Div div;
    Div fil;
    Div cell;
    Div cart;
    Div filt1;
	Div filt2;
	Div filt3;
	Div sort;
    Div log;
    Div pass;
    Div div1;
    Div fil1;
    Div nick;
    Div doc;
    Div src1;
    Div fil2;
    Div filts1;
    Div filts2;
    Div cart2;
    Div inslir;
    Div inslir2;
    Div inslir3;
    Div inslir4;
    Div inslir5;
    Div myorder;
    std::string z = "";
    sf::Color maincolor(0, 235, 235);
    while (window.isOpen())
    {
        if (!_connect) {
            db = new PostgreSQLConnection(_sql);
            delete lirika;
            lirika = new Lirika(db->executeQuery("SELECT * FROM Products.lirika"));
        }
        fps++;
        if (fps == 1200) {
            if (_sql != "host = localhost port = 5433 dbname = Apteka_Lirika user = pokup password = 52") {
                delete buf;
                buf = new Buffer(db->executeQuery("SELECT * FROM Buffer.request WHERE type = 'Buy'"));
            }
            else {
                delete lirika;
                lirika = new Lirika(db->executeQuery("SELECT * FROM Products.lirika"));
            }
			fps = 0;
        }
        if (_state == 0) {
            window.clear();
            sf::RectangleShape fon(sf::Vector2f(1400, 850));
            fon.setFillColor(sf::Color(255, 255, 255));
            sf::RectangleShape topbar(sf::Vector2f(1400, 100));
            topbar.setFillColor(maincolor);
            sf::RectangleShape leftbar(sf::Vector2f(300, 850));
            leftbar.setFillColor(maincolor);
            sf::RectangleShape rightbar(sf::Vector2f(300, 850));
            rightbar.setFillColor(maincolor);
            rightbar.setPosition(sf::Vector2f(1100, 0));
            sf::RectangleShape cartbar(sf::Vector2f(280, 740));
            cartbar.setFillColor(sf::Color(255, 255, 255));
            cartbar.setPosition(sf::Vector2f(1110, 100));
            sf::RectangleShape but(sf::Vector2f(106, 66));
            but.setFillColor(sf::Color(0, 0, 0));
            but.setPosition(sf::Vector2f(1287, 17));
            window.draw(fon);
            window.draw(topbar);
            window.draw(leftbar);
            window.draw(rightbar);
            window.draw(cartbar);
            window.draw(but);
            image(_wpath + L"\\aptekalirika.png", &window, 600, 100, sf::Vector2f(400, 0));
            image(_wpath + L"\\max.png", &window, 300, 850, sf::Vector2f(0, 0));
            div.Input({ 450, 110, 750, 130 }, &window, { 255, 255, 255, 255 }, { 0, 0, 0, 255 }, &z, 10);
            div.Button({ 760, 110, 850, 130 }, &window, { 0, 235, 235, 255 }, { 0, 0, 0, 255 }, "search", 10, search, lirika);
            div.Button({ 1290, 20, 1390, 80 }, &window, { 0, 235, 235, 255 }, { 0, 0, 0, 255 }, "login", 30, logining);
            fil.Button({ 860, 110, 950, 130 }, &window, { 0, 235, 235, 255 }, { 0, 0, 0, 255 }, "filter", 10, filter);
            std::map<std::string, int> count = lirika->GetCount();
            std::map<std::string, double> mean_price = lirika->GetMeanPrice();
			std::map<std::string, double> mean_quality = lirika->GetMeanQuality();
            cell_func(&window, maincolor, count, mean_quality, mean_price, lirika, &fil);
            if (!_isfilter) {
                if (count.size() > 6 + _cellmn) {
                    fil.Button({ 1030, 460, 1090, 490 }, &window, { 0, 235, 235, 255 }, { 0, 0, 0, 255 }, "next", 15, next);
                }
                if (_cellmn > 0) {
                    fil.Button({ 310, 460, 370, 490 }, &window, { 0, 235, 235, 255 }, { 0, 0, 0, 255 }, "back", 15, back);
                }
            }
            else {
                if (_filter.size() > 6 + _cellmn) {
                    fil.Button({ 1030, 460, 1090, 490 }, &window, { 0, 235, 235, 255 }, { 0, 0, 0, 255 }, "next", 15, next);
                }
                if (_cellmn > 0) {
                    fil.Button({ 310, 460, 370, 490 }, &window, { 0, 235, 235, 255 }, { 0, 0, 0, 255 }, "back", 15, back);
                }
            }
            sf::Text t4(_font);
            t4.setString("cart:");
            t4.setCharacterSize(30);
            t4.setPosition(sf::Vector2f(1120, 110));
            t4.setFillColor(sf::Color(0, 0, 0, 255));
            window.draw(t4);
            myorder.Button({ 1270, 110, 1380, 150 }, &window, { 0, 235, 235, 255 }, { 0, 0, 0, 255 }, "myorders", 20, myorders, db, "52");
            int i = -1;
            for (const auto& [name, pair] : _cart) {
                if (++i > 15) break;
                sf::Text t5(_font);
				t5.setString(name + "; count: " + pair.first + "; price: " + pair.second);
				t5.setCharacterSize(10);
				t5.setPosition(sf::Vector2f(1120, 150 + 15 * i));
				t5.setFillColor(sf::Color(0, 0, 0, 255));
				window.draw(t5);
                div.Button({ 1350, 152 + 15 * i, 1385, 163 + 15 * i }, &window, { 0, 235, 235, 255 }, { 0, 0, 0, 255 }, "del", 10, delbuyorder, name, lirika);
            }
            for (int j = 0; j < _cartdel.size(); j++) {
                _cart.erase(_cartdel.front());
                _cartdel.pop();
            }
            sf::Text t6(_font);
            t6.setString(_error);
            t6.setCharacterSize(30);
            int size = 300 - 4 - t6.getGlobalBounds().size.x;
            int size2 = 50 - 2 - t6.getCharacterSize() - t6.getLetterSpacing() / (30 / 5);
            t6.setPosition(sf::Vector2f(1100 + size / 2, 700 + size2 / 2));
            t6.setFillColor(sf::Color(255, 0, 0, 255));
            sf::Text t8(_font);
            t8.setString("recipe:");
            t8.setCharacterSize(20);
            t8.setPosition(sf::Vector2f(1120, 740));
            t8.setFillColor(sf::Color(0, 0, 0, 255));
            sf::Text t9(_font);
            t9.setString("address:");
            t9.setCharacterSize(20);
            t9.setPosition(sf::Vector2f(1120, 790));
            t9.setFillColor(sf::Color(0, 0, 0, 255));
            window.draw(t8);
            window.draw(t9);
            window.draw(t6);
            cart.Input({ 1120, 765, 1280, 785 }, &window, { 255, 255, 255, 255 }, { 0, 0, 0, 255 }, &z, 10);
            cart.Button({ 1285, 765, 1385, 785 }, &window, { 0, 235, 235, 255 }, { 0, 0, 0, 255 }, "recipe", 10, recipe);
            std::string address = cart2.Input({ 1120, 815, 1280, 835 }, &window, { 255, 255, 255, 255 }, { 0, 0, 0, 255 }, & z, 10);
            cart.Button({ 1285, 815, 1385, 835 }, &window, { 0, 235, 235, 255 }, { 0, 0, 0, 255 }, "order", 10, buyorder, db, address);
        }
        else if (_state == 1) {
            sf::RectangleShape box(sf::Vector2f(700, 650));
            box.setFillColor(maincolor);
            box.setPosition(sf::Vector2f(350, 150));
            sf::RectangleShape box2(sf::Vector2f(694, 644));
            box2.setFillColor(sf::Color(255, 255, 255));
            box2.setPosition(sf::Vector2f(353, 153));
            sf::Text t1(_font);
            t1.setString(_buffercell[0]);
            t1.setCharacterSize(30);
            int size = 694 - 4 - t1.getGlobalBounds().size.x;
            int size2 = 50 - 2 - t1.getCharacterSize() - t1.getLetterSpacing() / (30 / 5);
            t1.setPosition(sf::Vector2f(353 + size / 2, 600 + size2 / 2));
            t1.setFillColor(sf::Color(0, 0, 0, 255));
            sf::Text t2(_font);
            t2.setString("in stock: " + _buffercell[1] + "; mean price: " + _buffercell[2].substr(0, 4) + "; mean quality: " + _buffercell[3].substr(0, 4));
            t2.setCharacterSize(30);
            size = 694 - 4 - t2.getGlobalBounds().size.x;
            size2 = 50 - 2 - t2.getCharacterSize() - t2.getLetterSpacing() / (30 / 5);
            t2.setPosition(sf::Vector2f(353 + size / 2, 650 + size2 / 2));
            t2.setFillColor(sf::Color(0, 0, 0, 255));
            sf::Text t3(_font);
            t3.setString(_error);
            t3.setCharacterSize(30);
            size = 694 - 4 - t3.getGlobalBounds().size.x;
            size2 = 50 - 2 - t3.getCharacterSize() - t3.getLetterSpacing() / (30 / 5);
            t3.setPosition(sf::Vector2f(353 + size / 2, 740 + size2 / 2));
            t3.setFillColor(sf::Color(255, 0, 0, 255));
            window.draw(box);
            window.draw(box);
            window.draw(box2);
            window.draw(t1);
            window.draw(t2);
            window.draw(t3);
            image(_wpath + L"\\lir.png", &window, 300, 300, sf::Vector2f(550, 190));
            cell.Input({ 700, 700, 800, 740 }, &window, { 255, 255, 255, 255 }, { 0, 0, 0, 255 }, &z, 20, false, true);
            cell.Button({ 810, 700, 1000, 740 }, &window, { 0, 235, 235, 255 }, { 0, 0, 0, 255 }, "order", 20, order);
        }
        else if (_state == 2) {
            sf::RectangleShape filbar(sf::Vector2f(200, 300));
            filbar.setFillColor(maincolor);
            filbar.setPosition(sf::Vector2f(860, 110));
            sf::RectangleShape filbar1(sf::Vector2f(194, 294));
            filbar1.setFillColor(sf::Color(255, 255, 255));
            filbar1.setPosition(sf::Vector2f(863, 113));
            sf::Text t1(_font);
            t1.setString("filters:");
            t1.setCharacterSize(20);
            int size = 200 - t1.getGlobalBounds().size.x;
            int size2 = 30 - 2 - t1.getCharacterSize() - t1.getLetterSpacing() / (20 / 5);
            t1.setPosition(sf::Vector2f(860 + size / 2, 110 + size2 / 2));
            t1.setFillColor(sf::Color(0, 0, 0, 255));
            sf::Text t2(_font);
            t2.setString("count:");
            t2.setCharacterSize(20);
            t2.setPosition(sf::Vector2f(865, 140));
            t2.setFillColor(sf::Color(0, 0, 0, 255));
            sf::Text t3(_font);
            t3.setString("price:");
            t3.setCharacterSize(20);
            t3.setPosition(sf::Vector2f(865, 170));
            t3.setFillColor(sf::Color(0, 0, 0, 255));
            sf::Text t4(_font);
            t4.setString("quality:");
            t4.setCharacterSize(20);
            t4.setPosition(sf::Vector2f(865, 200));
            t4.setFillColor(sf::Color(0, 0, 0, 255));
            sf::Text t5(_font);
            t5.setString("sort:");
            t5.setCharacterSize(20);
            size = 200 - t5.getGlobalBounds().size.x;
            size2 = 30 - 2 - t5.getCharacterSize() - t5.getLetterSpacing() / (20 / 5);
            t5.setPosition(sf::Vector2f(860 + size / 2, 260 + size2 / 2));
            t5.setFillColor(sf::Color(0, 0, 0, 255));
            sf::Text t6(_font);
            t6.setString("count:");
            t6.setCharacterSize(20);
            t6.setPosition(sf::Vector2f(865, 290));
            t6.setFillColor(sf::Color(0, 0, 0, 255));
            sf::Text t7(_font);
            t7.setString("price:");
            t7.setCharacterSize(20);
            t7.setPosition(sf::Vector2f(865, 320));
            t7.setFillColor(sf::Color(0, 0, 0, 255));
            sf::Text t8(_font);
            t8.setString("quality:");
            t8.setCharacterSize(20);
            t8.setPosition(sf::Vector2f(865, 350));
            t8.setFillColor(sf::Color(0, 0, 0, 255));
            sf::Text t9(_font);
            t9.setString(_error);
            t9.setCharacterSize(20);
            size = 200 - t9.getGlobalBounds().size.x;
            size2 = 30 - 2 - t9.getCharacterSize() - t9.getLetterSpacing() / (20 / 5);
            t9.setPosition(sf::Vector2f(860 + size / 2, 380 + size2 / 2));
            t9.setFillColor(sf::Color(255, 0, 0, 255));
            window.draw(filbar);
            window.draw(filbar1);
            window.draw(t1);
            window.draw(t2);
            window.draw(t3);
            window.draw(t4);
            window.draw(t5);
            window.draw(t6);
            window.draw(t7);
            window.draw(t8);
            window.draw(t9);
            filt1.Input({960, 145, 1005, 165}, & window, {255, 255, 255, 255}, {0, 0, 0, 255}, & z, 10, false, true);
            filt1.Button({ 1010, 145, 1030, 165 }, & window, { 0, 235, 235, 255 }, { 0, 0, 0, 255 }, "<", 10, filtcount, lirika);
            filt1.Button({ 1035, 145, 1055, 165 }, &window, { 0, 235, 235, 255 }, { 0, 0, 0, 255 }, ">", 10, filtcount2, lirika);
            filt2.Input({ 960, 175, 1005, 195 }, & window, { 255, 255, 255, 255 }, { 0, 0, 0, 255 }, & z, 10, false, true);
            filt2.Button({ 1010, 175, 1030, 195 }, & window, { 0, 235, 235, 255 }, { 0, 0, 0, 255 }, "<", 10, filtprice, lirika);
            filt2.Button({ 1035, 175, 1055, 195 }, & window, { 0, 235, 235, 255 }, { 0, 0, 0, 255 }, ">", 10, filtprice2, lirika);
            filt3.Input({ 960, 205, 1005, 225 }, & window, { 255, 255, 255, 255 }, { 0, 0, 0, 255 }, & z, 10, false, true);
            filt3.Button({ 1010, 205, 1030, 225 }, & window, { 0, 235, 235, 255 }, { 0, 0, 0, 255 }, "<", 10, filtquality, lirika);
            filt3.Button({ 1035, 205, 1055, 225 }, & window, { 0, 235, 235, 255 }, { 0, 0, 0, 255 }, ">", 10, filtquality2, lirika);
            sort.Button({ 960, 235, 1055, 255 }, & window, { 0, 235, 235, 255 }, { 0, 0, 0, 255 }, "reset", 10, reset, lirika);
            sort.Button({ 960, 295, 1055, 315 }, & window, { 0, 235, 235, 255 }, { 0, 0, 0, 255 }, "sort", 10, sortcount, lirika);
            sort.Button({ 960, 325, 1055, 345 }, & window, { 0, 235, 235, 255 }, { 0, 0, 0, 255 }, "sort", 10, sortprice, lirika);
            sort.Button({ 960, 355, 1055, 375 }, & window, { 0, 235, 235, 255 }, { 0, 0, 0, 255 }, "sort", 10, sortquality, lirika);
        }
        else if (_state == 3) {
            sf::RectangleShape box(sf::Vector2f(700, 650));
            box.setFillColor(maincolor);
            box.setPosition(sf::Vector2f(350, 150));
            sf::RectangleShape box2(sf::Vector2f(694, 644));
            box2.setFillColor(sf::Color(255, 255, 255));
            box2.setPosition(sf::Vector2f(353, 153));
            sf::Text t1(_font);
            t1.setString("logining");
            t1.setCharacterSize(30);
            int size = 694 - 4 - t1.getGlobalBounds().size.x;
            int size2 = 50 - 2 - t1.getCharacterSize() - t1.getLetterSpacing() / (30 / 5);
            t1.setPosition(sf::Vector2f(353 + size / 2, 200 + size2 / 2));
            t1.setFillColor(sf::Color(0, 0, 0, 255));
            sf::Text t2(_font);
            t2.setString("login:");
            t2.setCharacterSize(30);
            size = 694 - 4 - t2.getGlobalBounds().size.x;
            size2 = 50 - 2 - t2.getCharacterSize() - t2.getLetterSpacing() / (30 / 5);
            t2.setPosition(sf::Vector2f(353 + size / 2, 350 + size2 / 2));
            t2.setFillColor(sf::Color(0, 0, 0, 255));
            sf::Text t4(_font);
            t4.setString("password:");
            t4.setCharacterSize(30);
            size = 694 - 4 - t4.getGlobalBounds().size.x;
            size2 = 50 - 2 - t4.getCharacterSize() - t4.getLetterSpacing() / (30 / 5);
            t4.setPosition(sf::Vector2f(353 + size / 2, 450 + size2 / 2));
            t4.setFillColor(sf::Color(0, 0, 0, 255));
            sf::Text t3(_font);
            t3.setString(_error);
            t3.setCharacterSize(30);
            size = 694 - 4 - t3.getGlobalBounds().size.x;
            size2 = 50 - 2 - t3.getCharacterSize() - t3.getLetterSpacing() / (30 / 5);
            t3.setPosition(sf::Vector2f(353 + size / 2, 740 + size2 / 2));
            t3.setFillColor(sf::Color(255, 0, 0, 255));
            window.draw(box);
            window.draw(box2);
            window.draw(t1);
            window.draw(t2);
            window.draw(t3);
            window.draw(t4);
            std::string login = log.Input({ 400, 400, 1000, 450 }, & window, { 255, 255, 255, 255 }, { 0, 0, 0, 255 }, & z, 30);
            pass.Input({ 400, 500, 1000, 550 }, & window, { 255, 255, 255, 255 }, { 0, 0, 0, 255 }, & z, 30, true);
            pass.Button({ 650, 600, 750, 650 }, & window, { 0, 235, 235, 255 }, { 0, 0, 0, 255 }, "login", 30, func_login, db, login);
            if (_logtry) {
                std::this_thread::sleep_for(std::chrono::milliseconds(50));
                delete db;
                db = new PostgreSQLConnection(_sql);
                _logtry = false;
                if (!_connect) {
                    _sql = "host = localhost port = 5433 dbname = Apteka_Lirika user = pokup password = 52";
                    _error = "Incorrect login or passwords!";
                }
                else {
                    PGresult* prov = db->executeQuery("SELECT * FROM Employees.sellers");
                    if (prov == nullptr) {
                        _sql = "host = localhost port = 5433 dbname = Apteka_Lirika user = pokup password = 52";
                        _error = "Incorrect login or passwords!";
                    }
                    else {
                        time_t mytime = time(NULL);
                        struct tm* now = localtime(&mytime);
                        if (now->tm_wday == 0 ? 7 : now->tm_wday == db->ReturnDay(prov)) {
                            seller->AddResult(db->executeQuery("SELECT * FROM Employees.sellers"));
                            buf = new Buffer(db->executeQuery("SELECT * FROM Buffer.request WHERE type = 'Buy'"));
                            _cellmn = 0;
                            _error = "";
                            _state = 4;
                        }
                        else {
                            _sql = "host = localhost port = 5433 dbname = Apteka_Lirika user = pokup password = 52";
                            _error = "Incorrect login or passwords!";
                        }
                    }
                }
            }
        }
        else if (_state == 4) {
            if (_bufrest) {
                delete buf;
                buf = new Buffer(db->executeQuery("SELECT * FROM Buffer.request WHERE type = 'Buy'"));
				_bufrest = false;
            }
            window.clear();
            sf::RectangleShape fon(sf::Vector2f(1400, 850));
            fon.setFillColor(sf::Color(255, 255, 255));
            sf::RectangleShape topbar(sf::Vector2f(1400, 100));
            topbar.setFillColor(maincolor);
            sf::RectangleShape leftbar(sf::Vector2f(300, 850));
            leftbar.setFillColor(maincolor);
            sf::RectangleShape rightbar(sf::Vector2f(300, 850));
            rightbar.setFillColor(maincolor);
            rightbar.setPosition(sf::Vector2f(1100, 0));
            sf::RectangleShape cartbar(sf::Vector2f(280, 740));
            cartbar.setFillColor(sf::Color(255, 255, 255));
            cartbar.setPosition(sf::Vector2f(1110, 100));
            sf::RectangleShape but(sf::Vector2f(106, 66));
            but.setFillColor(sf::Color(0, 0, 0));
            but.setPosition(sf::Vector2f(1287, 17));
            window.draw(fon);
            window.draw(topbar);
            window.draw(leftbar);
            window.draw(rightbar);
            window.draw(cartbar);
            window.draw(but);
            image(_wpath + L"\\aptekalirika.png", &window, 600, 100, sf::Vector2f(400, 0));
            image(_wpath + L"\\max.png", &window, 300, 850, sf::Vector2f(0, 0));
            //div1.Input({ 450, 110, 750, 130 }, & window, { 255, 255, 255, 255 }, { 0, 0, 0, 255 }, & z, 10);
            //div1.Button({ 760, 110, 850, 130 }, & window, { 0, 235, 235, 255 }, { 0, 0, 0, 255 }, "search", 10, search, lirika);
            div1.Button({ 1290, 20, 1390, 80 }, & window, { 0, 235, 235, 255 }, { 0, 0, 0, 255 }, "profile", 30, profile);
            //fil1.Button({ 860, 110, 950, 130 }, & window, { 0, 235, 235, 255 }, { 0, 0, 0, 255 }, "filter", 10, filter);
            cell_func_seller(&window, maincolor, buf, &fil, req);
            if (buf->GetCount() > 6 + _cellmn) {
                fil.Button({ 1030, 460, 1090, 490 }, &window, { 0, 235, 235, 255 }, { 0, 0, 0, 255 }, "next", 15, next);
            }
            if (_cellmn > 0) {
                fil.Button({ 310, 460, 370, 490 }, &window, { 0, 235, 235, 255 }, { 0, 0, 0, 255 }, "back", 15, back);
            }
            sf::Text t6(_font);
            t6.setString(_error);
            t6.setCharacterSize(30);
            int size = 300 - 4 - t6.getGlobalBounds().size.x;
            int size2 = 50 - 2 - t6.getCharacterSize() - t6.getLetterSpacing() / (30 / 5);
            t6.setPosition(sf::Vector2f(1100 + size / 2, 100 + size2 / 2));
            t6.setFillColor(sf::Color(255, 0, 0, 255));
            sf::Text t1(_font);
            t1.setString("name:");
            t1.setCharacterSize(20);
            t1.setPosition(sf::Vector2f(1120, 590));
            t1.setFillColor(sf::Color(0, 0, 0, 255));
            sf::Text t2(_font);
            t2.setString("quality:");
            t2.setCharacterSize(20);
            t2.setPosition(sf::Vector2f(1120, 640));
            t2.setFillColor(sf::Color(0, 0, 0, 255));
            sf::Text t3(_font);
            t3.setString("price:");
            t3.setCharacterSize(20);
            t3.setPosition(sf::Vector2f(1120, 690));
            t3.setFillColor(sf::Color(0, 0, 0, 255));
            sf::Text t8(_font);
            t8.setString("inspector_id:");
            t8.setCharacterSize(20);
            t8.setPosition(sf::Vector2f(1120, 740));
            t8.setFillColor(sf::Color(0, 0, 0, 255));
            sf::Text t9(_font);
            t9.setString("contractor_id:");
            t9.setCharacterSize(20);
            t9.setPosition(sf::Vector2f(1120, 790));
            t9.setFillColor(sf::Color(0, 0, 0, 255));
            window.draw(t1);
            window.draw(t2);
            window.draw(t3);
            window.draw(t8);
            window.draw(t9);
            window.draw(t6);
            std::string namel = inslir.Input({ 1120, 615, 1280, 635 }, & window, { 255, 255, 255, 255 }, { 0, 0, 0, 255 }, & z, 10);
            std::string qual = inslir2.Input({ 1120, 665, 1280, 685 }, & window, { 255, 255, 255, 255 }, { 0, 0, 0, 255 }, & z, 10, false, true);
            std::string pricel = inslir3.Input({ 1120, 715, 1280, 735 }, & window, { 255, 255, 255, 255 }, { 0, 0, 0, 255 }, & z, 10, false, true);
            std::string inspl = inslir4.Input({ 1120, 765, 1280, 785 }, & window, { 255, 255, 255, 255 }, { 0, 0, 0, 255 }, & z, 10, false, true);
            std::string contrl = inslir5.Input({ 1120, 815, 1280, 835 }, &window, { 255, 255, 255, 255 }, { 0, 0, 0, 255 }, &z, 10, false, true);
            std::string info = "";
            if (namel != "" && qual != "" && pricel != "" && inspl != "" && contrl != "") {
                _tryadd = "";
                try {
                    std::stod(qual); std::stod(pricel); std::stoi(inspl); std::stoi(contrl);
                    info = "CALL Products.lirika(" + inspl + ", " + seller->index + ", " + contrl + ", '" + namel + "', " + qual + ", CAST(" + pricel + " AS money))";
                }
                catch (...){
                    _tryadd = "Incorrect input data";
                    info = "";
                }
            }
            else {
                _tryadd = "Empty input data";
                info = "";
            }
            info = escapeString(info);
            inslir.Button({ 1285, 815, 1385, 835 }, & window, { 0, 235, 235, 255 }, { 0, 0, 0, 255 }, "add lirika", 10, insertlirika, db, info);
        }
        else if (_state == 5) {
            sf::RectangleShape box(sf::Vector2f(700, 650));
            box.setFillColor(maincolor);
            box.setPosition(sf::Vector2f(350, 150));
            sf::RectangleShape box2(sf::Vector2f(694, 644));
            box2.setFillColor(sf::Color(255, 255, 255));
            box2.setPosition(sf::Vector2f(353, 153));
            sf::Text t1(_font);
            t1.setString("profile");
            t1.setCharacterSize(30);
            int size = 694 - 4 - t1.getGlobalBounds().size.x;
            int size2 = 50 - 2 - t1.getCharacterSize() - t1.getLetterSpacing() / (30 / 5);
            t1.setPosition(sf::Vector2f(353 + size / 2, 200 + size2 / 2));
            t1.setFillColor(sf::Color(0, 0, 0, 255));
            sf::Text t2(_font);
            t2.setString("nickname: " + seller->nick);
            t2.setCharacterSize(30);
            t2.setPosition(sf::Vector2f(400, 460));
            t2.setFillColor(sf::Color(0, 0, 0, 255));
            sf::Text t4(_font);
            t4.setString("passport: " + seller->pass);
            t4.setCharacterSize(30);
            t4.setPosition(sf::Vector2f(400, 560));
            t4.setFillColor(sf::Color(0, 0, 0, 255));
            sf::Text t3(_font);
            t3.setString(_error);
            t3.setCharacterSize(30);
            size = 694 - 4 - t3.getGlobalBounds().size.x;
            size2 = 50 - 2 - t3.getCharacterSize() - t3.getLetterSpacing() / (30 / 5);
            t3.setPosition(sf::Vector2f(353 + size / 2, 740 + size2 / 2));
            t3.setFillColor(sf::Color(255, 0, 0, 255));
            window.draw(box);
            window.draw(box2);
            window.draw(t1);
            window.draw(t2);
            window.draw(t3);
            window.draw(t4);
            image(_wpath + L"\\boy.png", &window, 196, 196, sf::Vector2f(602, 250));
            nick.Input({ 400, 500, 700, 550 }, &window, { 255, 255, 255, 255 }, { 0, 0, 0, 255 }, &z, 30);
            nick.Button({ 710, 500, 1000, 550 }, & window, { 0, 235, 235, 255 }, { 0, 0, 0, 255 }, "change nickname", 30, func_nick, db, seller);
            doc.Input({ 400, 600, 700, 650 }, & window, { 255, 255, 255, 255 }, { 0, 0, 0, 255 }, & z, 30);
            doc.Button({ 710, 600, 1000, 650 }, & window, { 0, 235, 235, 255 }, { 0, 0, 0, 255 }, "change passport", 30, func_doc, db, seller);
        }
        else if (_state == 6) {
            sf::RectangleShape fon(sf::Vector2f(800, 750));
            fon.setFillColor(sf::Color(255, 255, 255));
            fon.setPosition(sf::Vector2f(300, 100));
            window.draw(fon);
            sf::RectangleShape box(sf::Vector2f(700, 650));
            box.setFillColor(maincolor);
            box.setPosition(sf::Vector2f(350, 150));
            sf::RectangleShape box2(sf::Vector2f(304, 644));
            box2.setFillColor(sf::Color(255, 255, 255));
            box2.setPosition(sf::Vector2f(353, 153));
            sf::RectangleShape box3(sf::Vector2f(387, 644));
            box3.setFillColor(sf::Color(255, 255, 255));
            box3.setPosition(sf::Vector2f(660, 153));
            sf::Text t52(_font);
            t52.setString("address:");
            t52.setCharacterSize(30);
            t52.setPosition(sf::Vector2f(356, 156));
            t52.setFillColor(sf::Color(0, 0, 0, 255));
            sf::Text t1(_font);
            t1.setString("order:");
            t1.setCharacterSize(30);
            t1.setPosition(sf::Vector2f(356, 156 + 30 * 2));
            t1.setFillColor(sf::Color(0, 0, 0, 255));
            sf::Text t2(_font);
            t2.setString("assortment:");
            t2.setCharacterSize(30);
            t2.setPosition(sf::Vector2f(663, 156));
            t2.setFillColor(sf::Color(0, 0, 0, 255));
            window.draw(box);
            window.draw(box2);
            window.draw(box3);
            window.draw(t52);
            window.draw(t1);
            window.draw(t2);
            src1.Input({ 840, 156, 940, 176 }, & window, { 255, 255, 255, 255 }, { 0, 0, 0, 255 }, & z, 10);
            src1.Button({ 943, 156, 993, 176 }, & window, { 0, 235, 235, 255 }, { 0, 0, 0, 255 }, "search", 10, searchrb, db, seller);
            fil2.Button({ 996, 156, 1046, 176 }, & window, { 0, 235, 235, 255 }, { 0, 0, 0, 255 }, "filter", 10, filterrb);
            sf::Text t3(_font);
            sf::Text t6(_font);
            t6.setString("name:                           count:");
            t6.setCharacterSize(20);
            t6.setPosition(sf::Vector2f(356, 196 + 30 * 2));
            t6.setFillColor(sf::Color(0, 0, 0, 255));
            window.draw(t6);
            int i = -1;
            std::string sql = "SELECT * FROM Products.lirika WHERE ( ";
            Request* elem = buf->GetRequesr(_orderindx);
            for (const auto& [name, z] : _orderseller) {
                i++;
                if (i > 13) { break; }
                if (elem->map[name] - z == 0) { continue; i--; }
				sql += "pack = '" + name + "' OR ";
                t3.setString(name + ": " + std::to_string(elem->map[name] - z));
                t3.setCharacterSize(20);
                t3.setPosition(sf::Vector2f(356, 226 + 30 * (i + 2)));
                t3.setFillColor(sf::Color(0, 0, 0, 255));
                window.draw(t3);
            }
            sf::Text t53(_font);
            t53.setString(elem->address);
            t53.setCharacterSize(20);
            t53.setPosition(sf::Vector2f(356, 196));
            t53.setFillColor(sf::Color(0, 0, 0, 255));
            window.draw(t53);
            image(elem->path, &window, 350, 644, sf::Vector2f(0, 150));
            if (sql == "SELECT * FROM Products.lirika WHERE ( ") {
                sql = "";
            }
            else {
                sql = sql.substr(0, sql.size() - 4);
                sql += " )";
                if (_sellerlirika != sql or _lirrest or _isfiltersel) {
                    delete lirika;
                    lirika = new Lirika(db->executeQuery(sql + _sellersearch + _filtersel + _sortsel));
                    _lirrest = false;
                    _isfiltersel = false;
                }
                _sellerlirika = sql;
            }
            i = -1;
            sf::Text t5(_font);
            t5.setString("inx: name:                         qual: pric:");
            t5.setCharacterSize(20);
            t5.setPosition(sf::Vector2f(663, 196));
            t5.setFillColor(sf::Color(0, 0, 0, 255));
            window.draw(t5);
            sf::Text t4(_font);
            Pack* temp = lirika->GetFirst();
            if (sql != "") { 
                while (temp != nullptr) {
                    i++;
                    if (i > 15) { break; }
                    if (_selleradd.count(temp->index)) { i--; temp = temp->next; continue; }
                    std::string bash = std::to_string(temp->index) + "  " + temp->name + " " + std::to_string(temp->quality).substr(0, 4) + " " + std::to_string(temp->price).substr(0, 4);
                    t4.setString(bash);
                    t4.setCharacterSize(20);
                    t4.setPosition(sf::Vector2f(663, 226 + 30 * i));
                    t4.setFillColor(sf::Color(0, 0, 0, 255));
                    window.draw(t4);
                    div.Button({ 1000, 226 + 30 * i, 1046, 254 + 30 * i }, &window, { 0, 235, 235, 255 }, { 0, 0, 0, 255 }, "add", 10, addrb, std::to_string(temp->index) + ";" + temp->name, lirika);
                    temp = temp->next;
                }
            }
            div.Button({ 740, 700, 840, 740 }, & window, { 0, 235, 0, 255 }, { 0, 0, 0, 255 }, "accept", 10, accept_order, db, buf, seller);
            div.Button({ 843, 700, 943, 740 }, & window, { 235, 0, 0, 255 }, { 0, 0, 0, 255 }, "reject", 10, reject_order, db, buf, seller);
            div.Button({ 946, 700, 1046, 740 }, & window, { 0, 235, 235, 255 }, { 0, 0, 0, 255 }, "reset", 10, reset_order);
            sf::Text te(_font);
            te.setString(_error);
            te.setCharacterSize(30);
            int size = 306 - 4 - te.getGlobalBounds().size.x;
            int size2 = 50 - 2 - te.getCharacterSize() - te.getLetterSpacing() / (30 / 5);
            te.setPosition(sf::Vector2f(740 + size / 2, 740 + size2 / 2));
            te.setFillColor(sf::Color(255, 0, 0, 255));
            window.draw(te);
        }
        else if (_state == 7) {
            sf::RectangleShape filbar(sf::Vector2f(200, 300));
            filbar.setFillColor(maincolor);
            filbar.setPosition(sf::Vector2f(860, 110));
            sf::RectangleShape filbar1(sf::Vector2f(194, 294));
            filbar1.setFillColor(sf::Color(255, 255, 255));
            filbar1.setPosition(sf::Vector2f(863, 113));
            sf::Text t1(_font);
            t1.setString("filters:");
            t1.setCharacterSize(20);
            int size = 200 - t1.getGlobalBounds().size.x;
            int size2 = 30 - 2 - t1.getCharacterSize() - t1.getLetterSpacing() / (20 / 5);
            t1.setPosition(sf::Vector2f(860 + size / 2, 110 + size2 / 2));
            t1.setFillColor(sf::Color(0, 0, 0, 255));
            sf::Text t2(_font);
            t2.setString("price:");
            t2.setCharacterSize(20);
            t2.setPosition(sf::Vector2f(865, 140));
            t2.setFillColor(sf::Color(0, 0, 0, 255));
            sf::Text t3(_font);
            t3.setString("quality:");
            t3.setCharacterSize(20);
            t3.setPosition(sf::Vector2f(865, 170));
            t3.setFillColor(sf::Color(0, 0, 0, 255));
            sf::Text t5(_font);
            t5.setString("sort:");
            t5.setCharacterSize(20);
            size = 200 - t5.getGlobalBounds().size.x;
            size2 = 30 - 2 - t5.getCharacterSize() - t5.getLetterSpacing() / (20 / 5);
            t5.setPosition(sf::Vector2f(860 + size / 2, 230 + size2 / 2));
            t5.setFillColor(sf::Color(0, 0, 0, 255));
            sf::Text t6(_font);
            t6.setString("price:");
            t6.setCharacterSize(20);
            t6.setPosition(sf::Vector2f(865, 260));
            t6.setFillColor(sf::Color(0, 0, 0, 255));
            sf::Text t7(_font);
            t7.setString("quality:");
            t7.setCharacterSize(20);
            t7.setPosition(sf::Vector2f(865, 290));
            t7.setFillColor(sf::Color(0, 0, 0, 255));
            sf::Text t9(_font);
            t9.setString(_error);
            t9.setCharacterSize(20);
            size = 200 - t9.getGlobalBounds().size.x;
            size2 = 30 - 2 - t9.getCharacterSize() - t9.getLetterSpacing() / (20 / 5);
            t9.setPosition(sf::Vector2f(860 + size / 2, 380 + size2 / 2));
            t9.setFillColor(sf::Color(255, 0, 0, 255));
            window.draw(filbar);
            window.draw(filbar1);
            window.draw(t1);
            window.draw(t2);
            window.draw(t3);
            window.draw(t5);
            window.draw(t6);
            window.draw(t7);
            window.draw(t9);
            filts1.Input({ 960, 145, 1005, 165 }, &window, { 255, 255, 255, 255 }, { 0, 0, 0, 255 }, &z, 10, false, true);
            filts1.Button({ 1010, 145, 1030, 165 }, &window, { 0, 235, 235, 255 }, { 0, 0, 0, 255 }, "<", 10, filtprices1, lirika);
            filts1.Button({ 1035, 145, 1055, 165 }, &window, { 0, 235, 235, 255 }, { 0, 0, 0, 255 }, ">", 10, filtprices2, lirika);
            filts2.Input({ 960, 175, 1005, 195 }, &window, { 255, 255, 255, 255 }, { 0, 0, 0, 255 }, &z, 10, false, true);
            filts2.Button({ 1010, 175, 1030, 195 }, &window, { 0, 235, 235, 255 }, { 0, 0, 0, 255 }, "<", 10, filtqualitys1, lirika);
            filts2.Button({ 1035, 175, 1055, 195 }, &window, { 0, 235, 235, 255 }, { 0, 0, 0, 255 }, ">", 10, filtqualitys2, lirika);
            sort.Button({ 960, 205, 1055, 225 }, &window, { 0, 235, 235, 255 }, { 0, 0, 0, 255 }, "reset", 10, resets, lirika);
            sort.Button({ 1010, 265, 1030, 285 }, &window, { 0, 235, 235, 255 }, { 0, 0, 0, 255 }, "\\", 10, sortprices1, lirika);
            sort.Button({ 1035, 265, 1055, 285 }, & window, { 0, 235, 235, 255 }, { 0, 0, 0, 255 }, "/", 10, sortprices2, lirika);
            sort.Button({ 1010, 295, 1030, 315 }, &window, { 0, 235, 235, 255 }, { 0, 0, 0, 255 }, "\\", 10, sortqualitys1, lirika);
            sort.Button({ 1035, 295, 1055, 315 }, & window, { 0, 235, 235, 255 }, { 0, 0, 0, 255 }, "/", 10, sortqualitys2, lirika);
        }
        else if (_state == 8) {
            sf::RectangleShape cartbar(sf::Vector2f(280, 740));
            cartbar.setFillColor(sf::Color(255, 255, 255));
            cartbar.setPosition(sf::Vector2f(1110, 100));
            window.draw(cartbar);
            sf::Text t4(_font);
            t4.setString("my orders:");
            t4.setCharacterSize(30);
            t4.setPosition(sf::Vector2f(1120, 110));
            t4.setFillColor(sf::Color(0, 0, 0, 255));
            window.draw(t4);
            int i = 0;
            std::queue <std::string> cook = _cookies;
            while (!cook.empty()) {
                i++;
                if (i > 15) { break; }
                std::string time = cook.front().substr(cook.front().find_last_of(";") + 1);
                std::string adress = cook.front().substr(cook.front().find_first_of(";") + 1);
                adress = adress.substr(0, adress.find_first_of(";"));
                std::string bash = cook.front();
                cook.pop();
                t4.setString(adress + " " + time);
                t4.setCharacterSize(10);
                t4.setPosition(sf::Vector2f(1120, 150 + 15 * i));
                t4.setFillColor(sf::Color(0, 0, 0, 255));
                window.draw(t4);
                div.Button({ 1330, 151 + 15 * i, 1380, 164 + 15 * i }, &window, { 0, 235, 235, 255 }, { 0, 0, 0, 255 }, "del", 10, deletemyorders, db, bash);
            }

        }
        window.display();
        while (const std::optional event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
            {
                window.close();
                return 0;
            }
            if (const auto* textEntered = event->getIf<sf::Event::TextEntered>())
            {
                if (textEntered->unicode < 128)
                {
                    z = unicode(textEntered->unicode);
                    if (z == "Esc") { 
                        if (_sql == "host = localhost port = 5433 dbname = Apteka_Lirika user = pokup password = 52") {
                            _state = 0;
                        }
                        else {
                            if (_state == 7) {
                                _state = 6;
                            }
                            else {
                                _state = 4;
                                _sellersearch = "";
                                _filtersel = "";
                                _sortsel = "";
                                delete lirika;
                                lirika = new Lirika(db->executeQuery(_sellerlirika));
                            }
                            
                        }
                        _error = ""; 
                    }
                }
            }
        }
    }

    std::cin.clear();
    std::cin.ignore(32767, '\n');
    std::cin.get();
}
//sfml-graphics-s.lib;sfml-window-s.lib;sfml-system-s.lib;winmm.lib;opengl32.lib;gdi32.lib;freetype.lib;libpq.lib;$(CoreLibraryDependencies);%(AdditionalDependencies)
//SFML_STATIC;%(PreprocessorDefinitions)
//sfml-graphics-s-d.lib;sfml-window-s-d.lib;sfml-system-s-d.lib;winmm.lib;opengl32.lib;gdi32.lib;freetype.lib;libpq.lib;$(CoreLibraryDependencies);%(AdditionalDependencies)
