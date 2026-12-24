#pragma once

#include <chrono>
#include <cmath>
#include <exception>
#include <filesystem>
#include <format>
#include <fstream>
#include <functional>
#include <iostream>
#include <regex>
#include <source_location>
#include <sstream>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

namespace color {
    inline constexpr const char *RESET = "\033[0m";
    inline constexpr const char *RED = "\033[91m";
    inline constexpr const char *GREEN = "\033[92m";
    inline constexpr const char *YELLOW = "\033[93m";
    inline constexpr const char *CYAN = "\033[96m";
    inline constexpr const char *GRAY = "\033[90m";
    inline constexpr const char *PASS = "\033[1;30;102m PASS \033[0m";
    inline constexpr const char *FAIL = "\033[1;30;101m FAIL \033[0m";
} // namespace color

namespace trim {
    inline std::string ansi(const std::string &text) {
        static const std::regex codes("\033\\[[0-9;]*m");
        return std::regex_replace(text, codes, "");
    }
} // namespace trim

inline std::string repeatString(const std::string &str, int count) {
    std::string result;
    for (int i = 0; i < count; i++)
        result += str;
    return result;
}

namespace hp {

    template <class T>
    std::string toText(const T &value) {
        if constexpr (requires(std::ostream &os) { os << value; }) {
            std::ostringstream os;
            os << std::boolalpha << value;
            return os.str();
        } else {
            return "<unprintable>";
        }
    }

    struct Failure {
        std::string where;
        std::string message;
    };

    struct StopTest {};

    struct TestContext {
        using Loc = std::source_location;

        std::filesystem::path out_dir;
        std::vector<std::string> notes;
        std::vector<Failure> failures;
        int passed_checks = 0;

        void msg(const std::string &text) {
            notes.push_back(text);
        }

        bool expect(bool cond, const std::string &message = "condition should be true", Loc loc = Loc::current()) {
            if (cond) {
                passed_checks++;
            } else {
                failures.push_back({std::format("{}:{}", loc.file_name(), loc.line()), message});
            }
            return cond;
        }

        void require(bool cond, const std::string &message = "required condition is false", Loc loc = Loc::current()) {
            if (!expect(cond, message, loc))
                throw StopTest{};
        }

        template <class A, class B>
        bool expect_eq(const A &actual, const B &expected, const std::string &message = "values should be equal", Loc loc = Loc::current()) {
            return compare(actual == expected, actual, "expected:", expected, message, loc);
        }

        template <class A, class B>
        bool expect_ne(const A &actual, const B &other, const std::string &message = "values should be different", Loc loc = Loc::current()) {
            return compare(actual != other, actual, "not:", other, message, loc);
        }

        template <class A, class B>
        bool expect_lt(const A &actual, const B &limit, const std::string &message = "value should be smaller", Loc loc = Loc::current()) {
            return compare(actual < limit, actual, "below:", limit, message, loc);
        }

        template <class A, class B>
        bool expect_gt(const A &actual, const B &limit, const std::string &message = "value should be bigger", Loc loc = Loc::current()) {
            return compare(actual > limit, actual, "above:", limit, message, loc);
        }

        bool expect_near(double actual, double expected, double tolerance = 1e-9, const std::string &message = "numbers should be close", Loc loc = Loc::current()) {
            return compare(std::abs(actual - expected) <= tolerance, actual, "near:", expected, message, loc);
        }

        bool expect_contains(std::string_view text, std::string_view part, const std::string &message = "text should contain the part", Loc loc = Loc::current()) {
            return compare(text.find(part) != std::string_view::npos, text, "contains:", part, message, loc);
        }

        template <class F>
        bool expect_throws(F fn, const std::string &message = "should throw an exception:", Loc loc = Loc::current()) {
            try {
                fn();
            } catch (...) {
                return expect(true, message, loc);
            }
            return expect(false, message, loc);
        }

        template <class F>
        bool expect_nothrow(F fn, const std::string &message = "should not throw:", Loc loc = Loc::current()) {
            try {
                fn();
            } catch (...) {
                return expect(false, message, loc);
            }
            return expect(true, message, loc);
        }

      private:
        template <class A, class B>
        bool compare(bool ok, const A &actual, const std::string &word, const B &expected, const std::string &message, Loc loc) {
            if (ok)
                return expect(true, message, loc);
            return expect(false, std::format("{}\n{:<10}{}\n{:<10}{}", message, word, toText(expected), "actual:", toText(actual)), loc);
        }
    };

    class Test {
      private:
        using TestFn = std::function<void(TestContext &)>;

        struct Case {
            std::string name;
            TestFn fn;
        };

        std::vector<Case> tests;

        static std::string line() {
            return std::string("  ") + color::GRAY + repeatString("-", 60) + color::RESET + "\n";
        }

        static std::string show(const std::string &name, const TestContext &ctx, double ms) {
            const bool ok = ctx.failures.empty();
            const int total = ctx.passed_checks + static_cast<int>(ctx.failures.size());

            std::string out = std::format("  {}  {:<32} {}{:>3}/{:<3} {:>9.2f} ms{}\n", ok ? color::PASS : color::FAIL, name, color::GRAY, ctx.passed_checks, total, ms, color::RESET);

            std::vector<std::string> items;
            for (const auto &note : ctx.notes)
                items.push_back(std::string(color::CYAN) + "note " + color::RESET + note);
            for (const auto &f : ctx.failures)
                items.push_back(std::string(color::RED) + "✘ " + color::CYAN + f.where + color::RESET + "\n" + f.message);

            for (std::size_t i = 0; i < items.size(); i++) {
                const bool last = (i + 1 == items.size());
                bool first = true;

                std::istringstream lines(items[i]);
                std::string text;
                while (std::getline(lines, text)) {
                    std::string branch = first ? (last ? "╰─ " : "├─ ") : (last ? "   " : "│  ");
                    out += std::format("        {}{}{}{}\n", color::GRAY, branch, color::RESET, text);
                    first = false;
                }
            }
            return out;
        }

        static void help() {
            std::cout << "Usage: tests [name] [options]\n\n"
                         "  name                         run only tests whose name contains it\n"
                         "  -l, --list                   list the tests\n"
                         "  -x, --stop                   stop at the first failing test\n"
                         "  -o, --output-dir <dir>       save test_report.txt in DIR\n"
                         "  -h, --help                   show this msg\n";
        }

        int execute(const std::string &filter, bool stop, const std::filesystem::path &out_dir) const {
            if (!out_dir.empty()) {
                std::error_code ec;
                std::filesystem::create_directories(out_dir, ec);
                if (ec) {
                    std::cout << color::RED << "Error: cannot create " << out_dir.string() << color::RESET << '\n';
                    return 1;
                }
            }

            std::string report;
            auto print = [&](const std::string &text) {
                std::cout << text << std::flush;
                report += text;
            };

            print(std::format("\n  {}Help_Test{}  {}by Help_Industries{}\n", color::CYAN, color::RESET, color::GRAY, color::RESET));
            print(line());

            int passed = 0, failed = 0, checks_passed = 0, checks_failed = 0;
            double total_ms = 0;
            std::string failed_names;

            for (const auto &test : tests) {
                if (test.name.find(filter) == std::string::npos)
                    continue;

                TestContext ctx;
                ctx.out_dir = out_dir;

                const auto start = std::chrono::steady_clock::now();
                try {
                    test.fn(ctx);
                } catch (const std::exception &e) {
                    ctx.failures.push_back({"exception", e.what()});
                } catch (...) {
                    ctx.failures.push_back({"exception", "unknown error"});
                }
                const std::chrono::duration<double, std::milli> time = std::chrono::steady_clock::now() - start;

                print(show(test.name, ctx, time.count()));

                total_ms += time.count();
                checks_passed += ctx.passed_checks;
                checks_failed += static_cast<int>(ctx.failures.size());

                if (ctx.failures.empty()) {
                    passed++;
                } else {
                    failed++;
                    failed_names += std::format("    {}✘{} {}\n", color::RED, color::RESET, test.name);
                    if (stop)
                        break;
                }
            }

            if (passed + failed == 0) {
                std::cout << color::RED << "  Error: no test matches '" << filter << "'" << color::RESET << '\n';
                return 1;
            }

            print("\n" + line());
            if (failed > 0)
                print(std::format("  {}Failed:{}\n{}\n", color::RED, color::RESET, failed_names));

            const int percent = passed * 100 / (passed + failed);
            const int filled = passed * 40 / (passed + failed);
            print(std::format("  {}{}{}{}{}  {}%\n\n", color::GREEN, repeatString("█", filled), color::RED, repeatString("░", 40 - filled), color::RESET, percent));
            print(std::format("  Tests   {}{} passed{}  {}{} failed{}\n", color::GREEN, passed, color::RESET, failed ? color::RED : color::GRAY, failed, color::RESET));
            print(std::format("  Checks  {} passed, {} failed\n", checks_passed, checks_failed));
            print(std::format("  Time    {}{:.2f} ms{}\n\n", color::YELLOW, total_ms, color::RESET));
            print(std::format("  {}\n\n", failed ? color::FAIL : color::PASS));

            if (!out_dir.empty()) {
                std::ofstream file(out_dir / "test_report.txt");
                file << trim::ansi(report);
                file.flush();
                if (!file) {
                    std::cout << color::RED << "Error: cannot write the report" << color::RESET << '\n';
                    return 1;
                }
            }
            return failed == 0 ? 0 : 1;
        }

      public:
        Test &add(const std::string &name, TestFn fn) {
            tests.push_back({name, fn});
            return *this;
        }

        int run(int argc = 0, char **argv = nullptr) const {
            std::string filter;
            std::filesystem::path out_dir;
            bool stop = false;

            for (int i = 1; argv && i < argc; i++) {
                const std::string arg = argv[i];
                if (arg == "-h" || arg == "--help") {
                    help();
                    return 0;
                } else if (arg == "-l" || arg == "--list") {
                    for (const auto &test : tests)
                        std::cout << "  " << color::CYAN << "• " << color::RESET << test.name << '\n';
                    return 0;
                } else if (arg == "-x" || arg == "--stop") {
                    stop = true;
                } else if (arg == "-o" && i + 1 < argc) {
                    out_dir = argv[++i];
                } else if (arg.starts_with('-') || !filter.empty()) {
                    std::cout << color::RED << "Error: bad argument '" << arg << "'" << color::RESET << '\n';
                    help();
                    return 1;
                } else {
                    filter = arg;
                }
            }
            return execute(filter, stop, out_dir);
        }
    };
} // namespace hp