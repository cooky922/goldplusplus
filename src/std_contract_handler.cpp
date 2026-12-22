#include <iostream>
#include <contracts>
#include <cxxabi.h>

void handle_contract_violation(const std::contracts::contract_violation& violation) {   
    std::cerr << "contract violation in function " << violation.location().function_name()
              << " at " << violation.location().file_name() << ':' << violation.location().line()
              << ": " << violation.comment();

    const char* delimiter = "\n[";

    std::cerr << delimiter << "assertion_kind:";
    switch (violation.kind()) {
        case std::contracts::assertion_kind::pre:
            std::cerr << " pre";
            break;
        case std::contracts::assertion_kind::post:
            std::cerr << " post";
            break;
        case std::contracts::assertion_kind::assert:
            std::cerr << " assert";
            break;
        default:
            std::cerr << " unknown" << (int) violation.semantic();
    }
    delimiter = ", ";

    std::cerr << delimiter << "semantic:";
    switch (violation.semantic()) {
        case std::contracts::evaluation_semantic::enforce:
            std::cerr << " enforce";
            break;
        case std::contracts::evaluation_semantic::observe:
            std::cerr << " observe";
            break;
        default:
            std::cerr << " unknown" << (int) violation.semantic();
    }
    delimiter = ", ";

    std::cerr << delimiter << "mode:";
    switch (violation.mode()) {
        case std::contracts::detection_mode::predicate_false:
            std::cerr << " predicate_false";
            break;
        case std::contracts::detection_mode::evaluation_exception:
            std::cerr << " evaluation_exception";
            break;
        default:
            std::cerr << "unknown";
    }
    delimiter = ", ";

    if (violation.mode() == std::contracts::detection_mode::evaluation_exception) {
        std::type_info *t = __cxxabiv1::__cxa_current_exception_type();
        if (t) {
            int status = -1;
            char *dem = 0;
            // Note that "name" is the mangled name.
            char const *name = t->name();
            dem = __cxxabiv1::__cxa_demangle(name, 0, 0, &status);
            std::cerr << ": threw an instance of '";
            std::cerr << ( status == 0 ? dem : name) << "'";
	    } else {
	        std::cerr << ": threw an unknown type";
        }
    }

    std::cerr << delimiter << "terminating:"
	          << (violation.is_terminating () ? " yes" : " no");

    if (delimiter[0] == ',')
        std::cerr << ']';

    std::cerr << std::endl;
}
