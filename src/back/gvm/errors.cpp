#pragma once

#include <string>
#include <iostream>
#include <termcolor.hpp>

namespace gvmc::rr {
    using namespace termcolor;

    enum struct OpError {
        InvalidWarning,
        ArgHasNullType,
        InvalidValueSize
    };

    void error(OpError e, const std::string& msg = "") {
        std::cerr << red << "; #E" << static_cast<int>(e) << " [ERROR] ";
        switch (e) {
        case OpError::InvalidWarning:
            std::cerr << "Invalid warning";
            break;
        case OpError::ArgHasNullType:
            std::cerr << "Invalid type of argument (NULL)";
            break;
        case OpError::InvalidValueSize:
            std::cerr << "Invalid size of argument (NULL)";
        }
        if (!msg.empty())
            std::cerr << " / " << msg;
        std::cerr << reset << std::endl;
    }

    enum struct OpWarning {
        TmpSpilled,
    };

    void warning(OpWarning w, const std::string& msg = "") {
        std::cout << yellow << "; #W" << static_cast<int>(w) << " [WARNING] ";
        switch (w) {
        case OpWarning::TmpSpilled:
            std::cout << "Temporary register spilled";
            break;
        }
        if (!msg.empty())
            std::cout << " / " << msg;
        std::cout << reset << std::endl;
    }
}
