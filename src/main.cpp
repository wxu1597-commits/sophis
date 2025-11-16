#include <iostream>
#include <expected>
#include <fstream>
#include <sstream>
#include <vector>
#include <format>
#include <memory>
#include <string>
#include <print>

enum class TokenType {
    Plus,
    Minus,
    Star,
    Slash,
    Number,
    LeftParen,
    RightParen,
    Eof,
};

std::string tokenToString(TokenType type) {
    switch (type) {
        case TokenType::Plus:
            return "Plus";
            break;
        case TokenType::Minus:
            return "Minus";
            break;
        case TokenType::Star:
            return "Star";
            break;
        case TokenType::Slash:
            return "Slash";
            break;
        case TokenType::Number:
            return "Number";
            break;
        case TokenType::Eof:
            return "Eof";
            break;
        case TokenType::LeftParen:
            return "LeftParen";
            break;
        case TokenType::RightParen:
            return "RightParen";
            break;

        default:
            return "Unknown";
            break;
    }
}

struct Token {
    TokenType type;
    std::string lexeme;
};

class Lexer {
  public:
    Lexer(const std::string &src) : source(src), pos(0), start(0) {};

    std::vector<Token> scanTokens() {
        while (!isAtEnd()) {
            start = pos;
            scanToken();
        }

        tokens.push_back({TokenType::Eof, ""});
        return tokens;
    }

  private:
    size_t pos;
    size_t start;
    std::string source;
    std::vector<Token> tokens;

    void scanToken() {
        char ch = advance();
        switch (ch) {
            case ' ':
            case '\r':
            case '\t':
            case '\n':
                break; // Ignore whitespace
            case '+':
                tokens.push_back({TokenType::Plus, "+"});
                break;
            case '-':
                tokens.push_back({TokenType::Minus, "-"});
                break;
            case '*':
                tokens.push_back({TokenType::Star, "*"});
                break;
            case '/':
                tokens.push_back({TokenType::Slash, "/"});
                break;
            case '(':
                tokens.push_back({TokenType::LeftParen, "("});
                break;
            case ')':
                tokens.push_back({TokenType::RightParen, ")"});
                break;
            case '0' ... '9':
                number();
                break;
            default:
                std::println("Unexpected character: {}", ch);
                break;
        }
    }

    void number() {
        while (isdigit(peek()))
            advance();

        if (peek() == '.' && isdigit(peekNext())) {
            advance();
            while (isdigit(peek()))
                advance();
        }

        std::string lexeme = source.substr(start, pos - start);
        tokens.push_back({TokenType::Number, lexeme});
    }

    inline bool isAtEnd() { return pos >= source.length(); }
    inline char advance() { return source[pos++]; }
    inline char peek() { return source[pos]; }
    inline char peekNext() {
        return pos + 1 >= source.length() ? '\0' : source[pos + 1];
    }
};

enum class NodeKind {
    Number,
    Binary,
};

struct AstNode {
    NodeKind kind;
    explicit AstNode(NodeKind kind) : kind(kind) {}
    virtual ~AstNode() = default;
};

struct NumberNode : AstNode {
    double value;
    NumberNode(double val) : AstNode(NodeKind::Number), value(val) {}
};

struct BinaryNode : AstNode {
    Token op;
    std::unique_ptr<AstNode> left;
    std::unique_ptr<AstNode> right;

    BinaryNode(std::unique_ptr<AstNode> left, Token op,
               std::unique_ptr<AstNode> right)
        : AstNode(NodeKind::Binary), op(op), left(std::move(left)),
          right(std::move(right)) {}
};

void printAst(const AstNode *node, int ident = 0) {
    auto pad = [&](int n) {
        for (int i = 0; i < n; ++i)
            std::print("  ");
    };

    if (!node) {
        pad(ident);
        return;
    }

    switch (node->kind) {
        case NodeKind::Number: {
            const NumberNode *number = static_cast<const NumberNode *>(node);
            pad(ident);
            std::println("Number({})", number->value);
            break;
        }
        case NodeKind::Binary: {
            const BinaryNode *binary = static_cast<const BinaryNode *>(node);
            pad(ident);
            std::println("Binary({})", binary->op.lexeme);
            printAst(binary->left.get(), ident + 1);
            printAst(binary->right.get(), ident + 1);
        }
    }
}

class Parser {
  public:
    Parser(const std::vector<Token> &tokens) : tokens(tokens), pos(0) {}

    std::unique_ptr<AstNode> parse() { return expression(); }

  private:
    std::vector<Token> tokens;
    size_t pos;

    std::unique_ptr<AstNode> expression() { return term(); }

    std::unique_ptr<AstNode> term() {
        auto node = factor();

        while (match({TokenType::Plus, TokenType::Minus})) {
            Token op   = previous();
            auto right = factor();
            node       = std::make_unique<BinaryNode>(std::move(node), op,
                                                      std::move(right));
        }

        return node;
    }

    std::unique_ptr<AstNode> factor() {
        auto node = primary();

        while (match({TokenType::Star, TokenType::Slash})) {
            Token op   = previous();
            auto right = primary();
            node       = std::make_unique<BinaryNode>(std::move(node), op,
                                                      std::move(right));
        }

        return node;
    }

    std::unique_ptr<AstNode> primary() {
        if (match({TokenType::Number})) {
            double value = std::stod(previous().lexeme);
            return std::make_unique<NumberNode>(value);
        }
        if (match({TokenType::LeftParen})) {
            auto expr = expression();
            match({TokenType::RightParen});
            return expr;
        }
        return nullptr;
    }

    inline bool isAtEnd() { return peek().type == TokenType::Eof; }

    inline Token advance() { return tokens[pos++]; }

    inline Token peek() { return tokens[pos]; }

    inline Token previous() { return tokens[pos - 1]; }

    bool match(std::vector<TokenType> types) {
        for (auto type : types) {
            if (peek().type == type) {
                advance();
                return true;
            }
        }
        return false;
    }
};

std::expected<double, std::string> eval(const AstNode *node) {
    if (!node) {
        return std::unexpected("");
    }

    switch (node->kind) {
        case NodeKind::Number: {
            const NumberNode *number = static_cast<const NumberNode *>(node);
            return number->value;
        }
        case NodeKind::Binary: {
            const BinaryNode *binary = static_cast<const BinaryNode *>(node);
            auto L1                  = eval(binary->left.get());
            auto R1                  = eval(binary->right.get());
            if (L1 && R1) {
                double L = L1.value();
                double R = R1.value();
                switch (binary->op.type) {
                    case TokenType::Plus:
                        return L + R;
                    case TokenType::Minus:
                        return L - R;
                    case TokenType::Star:
                        return L * R;
                    case TokenType::Slash: {
                        if (R == 0) {
                            std::println("ruozhi");
                        }
                        return L / R;
                    }
                }
            }
            else {
                return std::unexpected("Invalid binary operator");
            }
        }
    }

    return std::unexpected("Invalid AST Node");
}

int main(int argc, char **argv) {
    std::println("Hello, Sophis!");
    std::println("Type 'exit' or 'quit' to exit.");

    while (1) {
        std::print(">> ");
        std::string line;
        std::getline(std::cin, line);
        if (line.empty()) {
            continue;
        }
        else if (line == "exit" || line == "quit") {
            std::println("Goodbye!");
            break;
        }
        Lexer lexer(line);
        std::vector<Token> tokens = lexer.scanTokens();
        Parser parser(tokens);
        std::unique_ptr<AstNode> ast = parser.parse();
        printAst(ast.get());
        auto result = eval(ast.get());
        if (!result) {
            std::print("{}", result.error());
            continue;
        }
        double value = result.value();
        std::println("{}", value);
    }

    return 0;
}
