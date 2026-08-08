#include <httplib.h>
#include <iostream>

int main() {
    httplib::Server ser;

    ser.Get("/hello", [](const httplib::Request& req, httplib::Response& res) {
        res.set_content("Hello, world!", "text/plain");
    });

    ser.Get("/greet", [](const httplib::Request& req, httplib::Response& res) {
        std::string name = req.get_param_value("name");
        if(name.empty()) {
            name = "Guest";
        }
        res.set_content("Hello, " + name + "!", "text/plain");
    });

    std::cout << "Server running at http://localhost:8080" << std::endl;
    ser.listen("0.0.0.0", 8080);
    return 0;
}