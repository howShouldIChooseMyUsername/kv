#include <iostream>
#include <pybind11/pybind11.h>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <variant>

struct void_type {};


namespace py = pybind11;




std::vector<std::string> split_by_space(const std::string& s) {
    std::istringstream iss(s);
    std::vector<std::string> result;
    std::string token;

    if (s.find(' ') == std::string::npos) {
        PyErr_SetString(PyExc_SyntaxError, ".kv file must contain exactly one space separating key and value.");
        throw py::error_already_set();
    }

    while (iss >> token) {  // 공백 기준으로 자동 분리
        result.push_back(token);
    }

    if (result.size() != 2) {
        PyErr_SetString(PyExc_SyntaxError, ".kv file must be in key-value format.");
        throw py::error_already_set();
    }

    return result;
}

bool is_int(const std::string& s) {
    try {
        size_t pos;
        std::stoi(s, &pos);  // s를 int로 변환
        return pos == s.size();  // 변환 후 남은 문자열이 없으면 true
    } catch (...) {
        return false;  // 변환 실패하면 false
    }
}

bool is_float(const std::string& s) {
    try {
        size_t pos;
        std::stod(s, &pos);  // s를 double로 변환
        return pos == s.size();
    } catch (...) {
        return false;
    }
}

bool to_boolean(const std::string& s) {
    if (s == "true" || s == "True") {
        return true;
    }
    if (s == "false" || s == "False") {
        return false;
    }
    return false;
}

bool is_boolean(const std::string& s) {
    return (s == "true" || s == "True" || s == "false" || s == "False");
}

bool is_null(const std::string& s) {
    return (s == "null" || s == "None" || s == "Null" || s == "NULL");
}

bool ends_with(const std::string& s, const std::string& suffix) {
    if (s.size() < suffix.size()) return false;
    return s.compare(s.size() - suffix.size(), suffix.size(), suffix) == 0;
}


class kv {
    public:
    kv(const std::string& name) : filename(name) {
        if (filename == "" || filename.empty()) {
            throw py::value_error("File name is empty.");
        }

        if (!ends_with(filename, ".kv")) {
            PyErr_SetString(PyExc_FileNotFoundError, "Current file is not .kv file.");
            throw py::error_already_set();
        }

        std::ifstream file(filename);
        if (!file.is_open()) {
            PyErr_SetString(PyExc_RuntimeError, "Failed to open file.");
            throw py::error_already_set();
        }

        std::string line;
        while (std::getline(file, line)) {
            if (line.empty() || line[0] == '#') {
                continue;
            }

            std::vector<std::string> parts = split_by_space(line);
            std::string key = parts[0];
            std::string value = parts[1];

            if (is_int(value)) {
                kv_object[key] = py::cast(std::stoi(value));
            } else if (is_float(value)) {
                kv_object[key] = py::cast(std::stod(value));
            } else if (is_boolean(value)) {
                kv_object[key] = py::cast(to_boolean(value));
            } else {
                kv_object[key] = py::str(value);
            }
        }
        file.close();
    }
    py::object find_by(std::string& key) {
        auto it = kv_object.find(key);
        if (it == kv_object.end()) return py::none();
        return it->second;
    }

    py::object find_key_from_value(const py::object& value) {

        if (!py::isinstance<py::str>(value)) {
            PyErr_SetString(PyExc_TypeError, "Value must be a string.");
            throw py::error_already_set();
        }

        for (auto& [k, v] : kv_object) {
            if (value.equal(v)) {
                return py::str(k);
            }
        }
        return py::none();
    }

    py::object append(const py::dict& d, const bool return_success = false) {
        try {

            std::ofstream file;
            file.exceptions(std::ifstream::failbit | std::ifstream::badbit);
            file.open(filename, std::ios::app);

            for (auto& [k, v] : d) {
                std::string key = py::str(k);
                std::string value = py::str(v);

                file << "\n" << key << " " << value;
                kv_object[key] = v.cast<py::object>();
            }
            file.close();
            if (return_success) {
                return py::cast(true);
            }
            return py::none();
        } catch (const std::ofstream::failure& e) {
            PyErr_SetString(PyExc_RuntimeError, e.what());
            throw py::error_already_set();
        }

    }

    py::dict select_all() {
        py::dict result;
        for (auto& [key, value] : kv_object) {
            result[py::str(key)] = value;  // py::object 그대로 넣으면 파이썬에서 정상 사용 가능
        }
        return result;
    }


    private:
    std::string filename = "";
    std::unordered_map<std::string, py::object> kv_object;
};


py::dict load_kv(const std::string& filename) {
    if (filename.empty()) {
        throw py::value_error("File name is empty.");
    }
    if (!ends_with(filename, ".kv")) {
        throw py::value_error("Current file is not .kv file.");
    }
    std::ifstream file(filename);
    if (!file.is_open()) {
        PyErr_SetString(PyExc_RuntimeError, "Failed to open file.");
        throw py::error_already_set();
    }
    py::dict kv_dict;

    std::string line;
    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#') {
            continue;
        }
        std::vector<std::string> parts = split_by_space(line);
        std::string key = parts[0];
        std::string value = parts[1];
        if (is_int(value)) {
            kv_dict[py::str(key)] = std::stoi(value);
        } else if (is_float(value)) {
            kv_dict[py::str(key)] = std::stod(value);
        } else if (is_boolean(value)){
            kv_dict[py::str(key)] = to_boolean(value);
        } else if (is_null(value)) {
            kv_dict[py::str(key)] = py::none();
        } else {
            kv_dict[py::str(key)] = py::str(value);
        }
    }

    file.close();

    return kv_dict;
}


py::object load_kv_one_value(const std::string& filename, const std::string& key) {
    if (filename.empty()) {
        throw py::value_error("File name is empty.");
    }
    if (!ends_with(filename, ".kv")) {
        throw py::value_error("Current file is not .kv file.");
    }

    std::ifstream file(filename);
    if (!file.is_open()) {
        PyErr_SetString(PyExc_RuntimeError, "Failed to open file.");
        throw py::error_already_set();
    }

    std::string line;
    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#') {
            continue;
        }
        std::vector<std::string> parts = split_by_space(line);
        std::string k = parts[0];
        std::string value = parts[1];
        if (key == k) {
            if (is_int(value)) {
                return py::cast(std::stoi(value));
            }
            if (is_float(value)) {
                return py::cast(std::stod(value));
            }
            if (is_boolean(value)) {
                return py::cast(to_boolean(value));
            }
            if (is_null(value)) {
                return py::none();
            }
            return py::str(value);
        }
    }
    PyErr_SetString(PyExc_ValueError, "Cannot find key.");
    throw py::error_already_set();
}


PYBIND11_MODULE(kv, m) {
    m.doc() = "kv file loader";

    py::class_<kv>(m, "Kv")
        .def(py::init<const std::string&>())
        .def("find_by", &kv::find_by)
        .def("find_key_from_value", &kv::find_key_from_value)
        .def("append", &kv::append,
            py::arg("dict"),
            py::arg("return_success") = false
            )
        .def("select_all", &kv::select_all);


    m.def("load_kv", &load_kv, "load kv");
    m.def("load_kv_one_value", &load_kv_one_value, "load kv just one value only");
}