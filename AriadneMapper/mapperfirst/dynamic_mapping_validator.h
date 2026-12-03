#pragma once

#include <iosfwd>
#include <string>
#include <vector>

class Env;

enum class DynamicValidationSeverity {
    warning,
    error
};

struct DynamicValidationIssue {
    DynamicValidationSeverity severity = DynamicValidationSeverity::error;
    std::string code;
    std::string message;
};

struct DynamicValidationReport {
    std::vector<DynamicValidationIssue> issues;
    std::vector<int> recomputed_pe_units;
    int recomputed_max_units = 0;

    bool ok() const;
};

DynamicValidationReport validateDynamicMapping(const Env& env);
void printDynamicValidationReport(const DynamicValidationReport& report, std::ostream& output);
