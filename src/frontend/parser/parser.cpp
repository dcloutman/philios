#include "frontend/parser/parser.hpp"

#include "common/errors.hpp"
#include "frontend/ast/ast.hpp"
#include "frontend/lexer/token.hpp"

#include <algorithm>
#include <cstddef>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace philios {
namespace {

[[nodiscard]] bool isBaseTypeToken(TokenKind kind) noexcept {
    return kind == TokenKind::TypeInteger || kind == TokenKind::TypeString ||
           kind == TokenKind::TypeFunction || kind == TokenKind::TypeObject ||
           kind == TokenKind::KeywordNull || kind == TokenKind::TypeBoolean ||
           kind == TokenKind::TypeSymbol || kind == TokenKind::TypeFloat;
}

[[nodiscard]] bool isNullableBaseTypeToken(TokenKind kind) noexcept {
    return kind == TokenKind::TypeInteger || kind == TokenKind::TypeString ||
           kind == TokenKind::TypeFunction || kind == TokenKind::TypeObject ||
           kind == TokenKind::TypeBoolean || kind == TokenKind::TypeSymbol ||
           kind == TokenKind::TypeFloat;
}

[[nodiscard]] bool isNonDeclarableTypeWord(TokenKind kind) noexcept {
    return kind == TokenKind::TypeImmutableObject || kind == TokenKind::TypeNullObject ||
           kind == TokenKind::TypeUnsignedInteger;
}

[[nodiscard]] bool isCastTypeWordToken(TokenKind kind) noexcept {
    return kind == TokenKind::TypeInteger || kind == TokenKind::TypeString ||
           kind == TokenKind::TypeFunction || kind == TokenKind::TypeObject ||
           kind == TokenKind::TypeBoolean || kind == TokenKind::TypeSymbol ||
           kind == TokenKind::TypeFloat || kind == TokenKind::TypeImmutableObject ||
           kind == TokenKind::TypeNullObject || kind == TokenKind::TypeUnsignedInteger;
}

/// Whether @p kind is the keyword of a numeric pseudo-function that has a grammar rule (plan 0004
/// section 4.7.1). `round_float` and `round_float_banker` join in task 8, `floor` and `ceil` in
/// task 17, and `intdiv` in task 18; until then they stay reserved words with no rule.
[[nodiscard]] bool isNumericPseudoFunctionKeyword(TokenKind kind) noexcept {
    return kind == TokenKind::KeywordRound || kind == TokenKind::KeywordRoundBanker ||
           kind == TokenKind::KeywordRoundFloat ||
           kind == TokenKind::KeywordRoundFloatBanker || kind == TokenKind::KeywordFloor ||
           kind == TokenKind::KeywordCeil || kind == TokenKind::KeywordIntdiv;
}

[[nodiscard]] NumericFunction toNumericFunction(TokenKind kind) {
    switch (kind) {
    case TokenKind::KeywordRound:
        return NumericFunction::Round;
    case TokenKind::KeywordRoundBanker:
        return NumericFunction::RoundBanker;
    case TokenKind::KeywordRoundFloat:
        return NumericFunction::RoundFloat;
    case TokenKind::KeywordRoundFloatBanker:
        return NumericFunction::RoundFloatBanker;
    case TokenKind::KeywordFloor:
        return NumericFunction::Floor;
    case TokenKind::KeywordCeil:
        return NumericFunction::Ceil;
    case TokenKind::KeywordIntdiv:
        return NumericFunction::IntDiv;
    default:
        throw InternalError("Parser: invalid numeric pseudo-function token");
    }
}

[[nodiscard]] bool isAdjacentQuestion(const Token& questionToken, const Token& nextToken) noexcept {
    return nextToken.location.line == questionToken.location.line &&
           nextToken.location.column == questionToken.location.column + 1;
}

[[nodiscard]] TypeName toTypeName(TokenKind kind) {
    switch (kind) {
    case TokenKind::TypeInteger:
        return TypeName::Integer;
    case TokenKind::TypeString:
        return TypeName::String;
    case TokenKind::TypeFunction:
        return TypeName::Function;
    case TokenKind::TypeObject:
        return TypeName::Object;
    case TokenKind::KeywordNull:
        return TypeName::Null;
    case TokenKind::TypeBoolean:
        return TypeName::Boolean;
    case TokenKind::TypeSymbol:
        return TypeName::Symbol;
    case TokenKind::TypeFloat:
        return TypeName::Float;
    default:
        throw InternalError("Parser: invalid type token");
    }
}

} // namespace

class ParserImpl final {
public:
    ParserImpl(std::span<const Token> tokens, std::size_t maxNesting) noexcept
        : tokens_(tokens), maxNesting_(maxNesting) {}

    [[nodiscard]] Program parseProgram() {
        Program program;
        while (!isAtEnd()) {
            if (peek().kind == TokenKind::EndOfInput) {
                break;
            }
            program.push_back(parseModuleItem());
        }
        [[maybe_unused]] const Token& end = expect(TokenKind::EndOfInput, "expected end of input");
        return program;
    }

private:
    /// An expression subtree together with its tree height (plan 0004 section 4.8.7), carried
    /// bottom-up from the parse function that built it to its parent.
    ///
    /// Height: a literal or name is 0; a UnaryExpr (`!` or unary `-`), a BinaryExpr (any
    /// operator), a CallExpr,
    /// an EchoCall, a TypeofCall, and a NumericCall are 1 plus the largest height of their
    /// operands or arguments (a call's callee name is not an argument). A group is 1 plus the
    /// height of the expression inside it although it has no node: its height is carried here,
    /// never stored in the AST. Owns the node; @c node is never null once built.
    ///
    /// Declared here, at the top of the private section, so that parse functions declared below
    /// can return it (plan 0004 task 11; see the section comment above checkExpressionHeight).
    struct ParsedExpression {
        /// The subtree; ownership passes to the parent node or to the caller.
        std::unique_ptr<ASTNode> node{};
        /// The subtree's height, counting every group that encloses its root (DQ-8).
        std::size_t height{0};
    };

    [[nodiscard]] const Token& peek(std::size_t offset = 0) const {
        const std::size_t index = position_ + offset;
        if (index >= tokens_.size()) {
            throw InternalError("Parser: token stream ended unexpectedly");
        }
        return tokens_[index];
    }

    [[nodiscard]] bool isAtEnd() const {
        return peek().kind == TokenKind::EndOfInput;
    }

    [[nodiscard]] const Token& advance() {
        const Token& token = peek();
        if (!isAtEnd()) {
            ++position_;
        }
        return token;
    }

    [[nodiscard]] const Token& expect(TokenKind kind, std::string_view message) {
        if (peek().kind != kind) {
            rejectMinusMinus(peek());
            throw SyntaxError(peek().location, std::string(message));
        }
        return advance();
    }

    void enterNesting(SourceLocation location) {
        if (nesting_ >= maxNesting_) {
            throw SyntaxError(location, "nesting exceeds parser limit");
        }
        ++nesting_;
    }

    void leaveNesting() noexcept {
        if (nesting_ > 0) {
            --nesting_;
        }
    }

    [[nodiscard]] DeclaredType parseDeclaredType(std::string_view expectedMessage) {
        if (peek().kind == TokenKind::Question) {
            const Token& questionToken = advance();
            const Token& nextToken = peek();
            if (!isAdjacentQuestion(questionToken, nextToken)) {
                throw SyntaxError(questionToken.location, std::string(expectedMessage));
            }
            if (!isNullableBaseTypeToken(nextToken.kind)) {
                rejectMinusMinus(nextToken);
                throw SyntaxError(nextToken.location, std::string(expectedMessage));
            }
            const Token& baseToken = advance();
            return DeclaredType{toTypeName(baseToken.kind), true};
        }

        if (!isBaseTypeToken(peek().kind) && !isNonDeclarableTypeWord(peek().kind)) {
            rejectMinusMinus(peek());
            throw SyntaxError(peek().location, std::string(expectedMessage));
        }
        const Token& typeToken = advance();
        if (!isBaseTypeToken(typeToken.kind)) {
            throw SyntaxError(typeToken.location, std::string(expectedMessage));
        }
        return DeclaredType{toTypeName(typeToken.kind), false};
    }

    [[nodiscard]] std::shared_ptr<const FunctionDecl> parseFunctionDecl() {
        [[maybe_unused]] const Token& functionKeyword =
            expect(TokenKind::KeywordFunction, "expected function");
        const Token& nameToken = expect(TokenKind::Identifier, "expected function name");
        [[maybe_unused]] const Token& leftParen = expect(TokenKind::LeftParen, "expected (");

        std::vector<std::unique_ptr<Param>> params;
        if (peek().kind != TokenKind::RightParen) {
            for (;;) {
                const Token& paramName = expect(TokenKind::Identifier, "expected parameter name");
                [[maybe_unused]] const Token& paramColon =
                    expect(TokenKind::Colon, "expected : after parameter name");
                params.push_back(std::make_unique<Param>(paramName.location, paramName.text,
                                                         parseDeclaredType("expected parameter type")));
                if (peek().kind == TokenKind::Comma) {
                    [[maybe_unused]] const Token& comma = advance();
                    if (peek().kind == TokenKind::RightParen) {
                        throw SyntaxError(peek().location, "trailing comma in parameters");
                    }
                    continue;
                }
                break;
            }
        }

        [[maybe_unused]] const Token& rightParen = expect(TokenKind::RightParen, "expected )");

        std::optional<DeclaredType> returnType;
        [[maybe_unused]] const Token& headerColon =
            expect(TokenKind::Colon, "expected : before function body");
        if (peek().kind != TokenKind::Newline) {
            returnType = parseDeclaredType("expected return type");
            [[maybe_unused]] const Token& bodyColon =
                expect(TokenKind::Colon, "expected : before function body");
        }
        [[maybe_unused]] const Token& headerNewline =
            expect(TokenKind::Newline, "expected newline after function header");

        std::unique_ptr<Block> body = parseBlock();
        return std::make_shared<const FunctionDecl>(nameToken.location, nameToken.text,
                                                    std::move(params), returnType,
                                                    std::move(body));
    }

    [[nodiscard]] std::unique_ptr<Block> parseBlock() {
        const Token& indent = expect(TokenKind::Indent, "expected indented block");
        enterNesting(indent.location);
        std::vector<std::unique_ptr<ASTNode>> statements;
        if (peek().kind == TokenKind::Dedent) {
            leaveNesting();
            throw SyntaxError(peek().location, "empty block");
        }
        while (peek().kind != TokenKind::Dedent) {
            statements.push_back(parseStatement());
        }
        [[maybe_unused]] const Token& dedent = expect(TokenKind::Dedent, "expected dedent");
        leaveNesting();
        return std::make_unique<Block>(statements.front()->location(), std::move(statements));
    }

    /// Parses `suite := NEWLINE block`, the body of a compound statement after its `:`.
    ///
    /// - A token other than the end of the line after the `:` is the syntax error
    ///   `expected newline after :` at that token.
    /// - The block is parsed by parseBlock, so it reports `expected indented block` and
    ///   `empty block`, and its `Indent` opens exactly one parser nesting level (level 257 fails
    ///   with `nesting exceeds parser limit` at that `Indent`).
    ///
    /// Pre: the `:` that introduces the suite has been consumed.
    /// Returns the suite's block; never null.
    /// Throws SyntaxError as above or from a statement of the block; InternalError;
    /// std::bad_alloc.
    [[nodiscard]] std::unique_ptr<Block> parseSuite() {
        [[maybe_unused]] const Token& newlineAfterColon =
            expect(TokenKind::Newline, "expected newline after :");
        return parseBlock();
    }

    /// Parses `boundStmt := 'bound' ':' suite` into a BoundStmt located at `bound`.
    ///
    /// - A token other than `:` after `bound` is the syntax error `expected : after bound` at
    ///   that token.
    /// - The suite is parsed by parseSuite.
    ///
    /// Pre: peek() is KeywordBound.
    /// Returns the BoundStmt; never null.
    /// Throws SyntaxError as above or from parseSuite; InternalError; std::bad_alloc.
    [[nodiscard]] std::unique_ptr<ASTNode> parseBoundStatement() {
        const Token& boundKeyword = expect(TokenKind::KeywordBound, "expected bound");
        [[maybe_unused]] const Token& colon =
            expect(TokenKind::Colon, "expected : after bound");
        return std::make_unique<BoundStmt>(boundKeyword.location, parseSuite());
    }

    /// Parses `ifStmt := 'if' expression ':' suite { 'elseif' expression ':' suite }
    /// [ 'else' ':' suite ]` into an IfStmt located at `if`.
    ///
    /// - A missing condition is the existing `invalid expression` where the condition is
    ///   expected. A condition not followed by `:` is the syntax error
    ///   `expected : after condition` at that token.
    /// - A token other than `:` after `else` (including the `if` of `else if c:`) is the syntax
    ///   error `expected : after else` at that token.
    /// - Every suite is parsed by parseSuite.
    /// - An `elseif` or `else` continues the statement only when it is the token directly after
    ///   the `Dedent` that closes the `if` suite or an `elseif` suite of this statement, which is
    ///   at the same indentation as the `if`. After the `else` suite the statement ends.
    /// - Every condition counts for the block-level-plus-height rule with the block level of the
    ///   `if` statement, not of a suite.
    /// - The `elseif` clauses are read in a loop: the native stack used does not depend on their
    ///   number.
    ///
    /// Pre: peek() is KeywordIf at the start of a statement.
    /// Returns the IfStmt; never null.
    /// Throws SyntaxError as above, from a condition, or from parseSuite; InternalError;
    /// std::bad_alloc.
    [[nodiscard]] std::unique_ptr<ASTNode> parseIfStatement() {
        const Token& ifKeyword = expect(TokenKind::KeywordIf, "expected if");
        const std::size_t ifBlockLevel = blockLevel_;
        std::vector<IfClause> clauses;

        blockLevel_ = ifBlockLevel;
        std::unique_ptr<ASTNode> firstCondition = parseExpression();
        [[maybe_unused]] const Token& firstColon =
            expect(TokenKind::Colon, "expected : after condition");
        clauses.push_back(IfClause{std::move(firstCondition), parseSuite()});

        while (peek().kind == TokenKind::KeywordElseif) {
            [[maybe_unused]] const Token& elseifKeyword =
                expect(TokenKind::KeywordElseif, "expected elseif");
            blockLevel_ = ifBlockLevel;
            std::unique_ptr<ASTNode> condition = parseExpression();
            [[maybe_unused]] const Token& colon =
                expect(TokenKind::Colon, "expected : after condition");
            clauses.push_back(IfClause{std::move(condition), parseSuite()});
        }

        std::unique_ptr<Block> elseBlock;
        if (peek().kind == TokenKind::KeywordElse) {
            [[maybe_unused]] const Token& elseKeyword =
                expect(TokenKind::KeywordElse, "expected else");
            [[maybe_unused]] const Token& colon =
                expect(TokenKind::Colon, "expected : after else");
            elseBlock = parseSuite();
        }

        return std::make_unique<IfStmt>(ifKeyword.location, std::move(clauses),
                                        std::move(elseBlock));
    }

    /// Parses `whileStmt := 'while' expression ':' suite` into a WhileStmt located at `while`.
    ///
    /// - A missing condition is the existing `invalid expression` where the condition is
    ///   expected. A condition not followed by `:` is the syntax error
    ///   `expected : after condition` at that token.
    /// - A grouped condition (`while (c):`) is an ordinary group; it gives the same WhileStmt
    ///   as `while c:` apart from locations.
    /// - The suite is parsed by parseSuite.
    /// - The condition counts for the block-level-plus-height rule with the block level of the
    ///   `while` statement, not of its suite.
    ///
    /// Pre: peek() is KeywordWhile at the start of a statement.
    /// Returns the WhileStmt; never null.
    /// Throws SyntaxError as above, from the condition, or from parseSuite; InternalError;
    /// std::bad_alloc.
    [[nodiscard]] std::unique_ptr<ASTNode> parseWhileStatement() {
        const Token& whileKeyword = expect(TokenKind::KeywordWhile, "expected while");
        const std::size_t whileBlockLevel = blockLevel_;
        blockLevel_ = whileBlockLevel;
        std::unique_ptr<ASTNode> condition = parseExpression();
        [[maybe_unused]] const Token& colon =
            expect(TokenKind::Colon, "expected : after condition");
        return std::make_unique<WhileStmt>(whileKeyword.location, std::move(condition),
                                           parseSuite());
    }

    [[nodiscard]] std::unique_ptr<ASTNode> parseStatement() {
        blockLevel_ = nesting_;
        rejectMinusMinus(peek());
        if (peek().kind == TokenKind::KeywordReturn) {
            return parseReturnStatement();
        }
        if (peek().kind == TokenKind::KeywordPass) {
            const Token& token = advance();
            rejectMinusMinus(peek());
            [[maybe_unused]] const Token& newlineAfterPass =
                expect(TokenKind::Newline, "expected newline after pass");
            return std::make_unique<PassStmt>(token.location);
        }
        if (peek().kind == TokenKind::KeywordFunction) {
            throw SyntaxError(peek().location, "nested function declarations are not allowed");
        }
        if (peek().kind == TokenKind::KeywordLet || peek().kind == TokenKind::KeywordConst) {
            const TokenKind declarationKind = peek().kind;
            VariableDeclarationParts parts = parseVariableDeclarationParts();
            if (declarationKind == TokenKind::KeywordLet) {
                return std::make_unique<LetDecl>(parts.keywordLocation, parts.name,
                                                 parts.nameLocation, parts.type,
                                                 std::move(parts.initializer));
            }
            if (declarationKind == TokenKind::KeywordConst) {
                return std::make_unique<ConstDecl>(parts.keywordLocation, parts.name,
                                                   parts.nameLocation, parts.type,
                                                   std::move(parts.initializer));
            }
            throw InternalError("Parser: invalid declaration kind");
        }
        if (peek().kind == TokenKind::KeywordSymbol) {
            const Token& nameToken = parseSymbolDeclarationName();
            return std::make_unique<SymbolDecl>(nameToken.location, nameToken.text);
        }
        if (peek().kind == TokenKind::KeywordBound) {
            return parseBoundStatement();
        }
        if (peek().kind == TokenKind::KeywordIf) {
            return parseIfStatement();
        }
        if (peek().kind == TokenKind::KeywordWhile) {
            return parseWhileStatement();
        }
        if (peek().kind == TokenKind::KeywordElseif) {
            throw SyntaxError(peek().location, "elseif without if");
        }
        if (peek().kind == TokenKind::KeywordElse) {
            throw SyntaxError(peek().location, "else without if");
        }

        // An identifier can start a call, an assignment, or a syntax error at the next token.
        if (peek().kind == TokenKind::Identifier) {
            if (peek(1).kind == TokenKind::LeftParen) {
                ParsedExpression call = parseCallExpression();
                [[maybe_unused]] const Token& newlineAfterExpr =
                    expect(TokenKind::Newline, "expected newline after expression statement");
                return std::make_unique<ExprStmt>(std::move(call.node));
            }
            if (peek(1).kind == TokenKind::Assign) {
                return parseAssignStatement();
            }
            // `a === b` and `a !== b`: the second `=` row of §5.2 wins (developer decision).
            if ((peek(1).kind == TokenKind::EqualEqual || peek(1).kind == TokenKind::BangEqual) &&
                peek(2).kind == TokenKind::Assign) {
                throw SyntaxError(peek(2).location, "invalid expression");
            }
            // `x: Integer = 1` is a declaration without its keyword. A `:` that ends the line is
            // more likely a misspelled suite header, such as `esle:`.
            if (peek(1).kind == TokenKind::Colon && peek(2).kind != TokenKind::Newline) {
                throw SyntaxError(peek(1).location, "expected let or const before declaration");
            }
            rejectMinusMinus(peek(1));
            throw SyntaxError(peek(1).location, "invalid statement");
        }
        // Plan 0002 §3.3: `exprStmt := ( callExpr | pseudoCall ) NEWLINE`.
        if (peek().kind == TokenKind::KeywordEcho || peek().kind == TokenKind::KeywordTypeof) {
            ParsedExpression pseudoCall = parsePseudoCall();
            [[maybe_unused]] const Token& newlineAfterPseudoCall =
                expect(TokenKind::Newline, "expected newline after expression statement");
            return std::make_unique<ExprStmt>(std::move(pseudoCall.node));
        }
        // Plan 0004 section 4.7.1: a numeric pseudo-call may be a statement like any pseudo-call.
        if (isNumericPseudoFunctionKeyword(peek().kind)) {
            ParsedExpression numericCall = parseNumericCall();
            [[maybe_unused]] const Token& newlineAfterNumericCall =
                expect(TokenKind::Newline, "expected newline after expression statement");
            return std::make_unique<ExprStmt>(std::move(numericCall.node));
        }
        throw SyntaxError(peek().location, "invalid statement");
    }

    [[nodiscard]] std::unique_ptr<ASTNode> parseReturnStatement() {
        const Token& keyword = expect(TokenKind::KeywordReturn, "expected return");
        std::unique_ptr<ASTNode> value;
        if (peek().kind != TokenKind::Newline) {
            value = parseExpression();
        }
        rejectMinusMinus(peek());
        [[maybe_unused]] const Token& newlineAfterReturn =
            expect(TokenKind::Newline, "expected newline after return");
        return std::make_unique<ReturnStmt>(keyword.location, std::move(value));
    }

    [[nodiscard]] std::unique_ptr<ASTNode> parseExpression() {
        if (peek().kind == TokenKind::KeywordIf) {
            return parseConditional().node;
        }
        return parseEquality().node;
    }

    /// Parses `conditional := 'if' expression 'then' expression 'else' expression` into a
    /// ConditionalExpr located at `if`, where an `expression` is expected
    /// (`expression := conditional | equality`).
    ///
    /// Rules to implement:
    /// - The ternary enters one parser nesting level at its `if` (enterNesting at the `if`, so
    ///   level 257 fails there with `nesting exceeds parser limit`) and releases it when the
    ///   `else` branch is complete, also on every error path.
    /// - Each of the three parts is a full `expression`, so a part may itself be a ternary. The
    ///   `else` branch extends as far right as the expression does, which makes the ternary
    ///   right-associative.
    /// - A token other than `then` where `then` is expected is the syntax error
    ///   `expected then in conditional expression` at that token.
    /// - A token other than `else` where `else` is expected, including `elseif` and the end of
    ///   the line, is the syntax error `expected else in conditional expression` at that token.
    /// - A missing part (`if c then else 2`, `if c then 1 else` at end of line) is the existing
    ///   `invalid expression` where the part is expected.
    /// - The height is 1 plus the largest height of the three parts, checked with
    ///   checkExpressionHeight at the `if`.
    ///
    /// Pre: peek() is KeywordIf, in a position where an `expression` is expected.
    /// Returns the ConditionalExpr and its height; the node is never null.
    /// Throws SyntaxError as above or from the parts; InternalError; std::bad_alloc.
    [[nodiscard]] ParsedExpression parseConditional() {
        const Token& ifToken = expect(TokenKind::KeywordIf, "expected if");
        enterNesting(ifToken.location);
        ParsedExpression condition;
        ParsedExpression thenBranch;
        ParsedExpression elseBranch;
        try {
            condition = peek().kind == TokenKind::KeywordIf ? parseConditional() : parseEquality();
            [[maybe_unused]] const Token& thenToken =
                expect(TokenKind::KeywordThen, "expected then in conditional expression");
            thenBranch = peek().kind == TokenKind::KeywordIf ? parseConditional() : parseEquality();
            [[maybe_unused]] const Token& elseToken =
                expect(TokenKind::KeywordElse, "expected else in conditional expression");
            elseBranch = peek().kind == TokenKind::KeywordIf ? parseConditional() : parseEquality();
        } catch (...) {
            leaveNesting();
            throw;
        }
        leaveNesting();

        const std::size_t expressionHeight =
            1 + std::max(condition.height, std::max(thenBranch.height, elseBranch.height));
        checkExpressionHeight(expressionHeight, ifToken.location);
        return ParsedExpression{
            std::make_unique<ConditionalExpr>(ifToken.location, std::move(condition.node),
                                              std::move(thenBranch.node),
                                              std::move(elseBranch.node)),
            expressionHeight,
        };
    }

    /// Parses `pseudoCall := ( 'echo' | 'typeof' ) '(' [ args ] ')'` (plan 0002 §3.3; D8, D16,
    /// D17, D20) into an EchoCall or TypeofCall located at the keyword.
    ///
    /// Rules to implement:
    /// - A keyword not followed by `(` is the plan 0001 D27 reserved-word syntax error at the
    ///   keyword (`return echo`, a statement `echo`, `typeof(echo)`).
    /// - The argument list is one parser nesting level, exactly like a call's: its `(` goes
    ///   through enterNesting, so level 257 fails at that `(`. A trailing comma is the plan 0001
    ///   syntax error at the `)`.
    /// - After the argument list is parsed, a count other than one is a syntax error at the
    ///   keyword (D17).
    /// - For `echo` only, an IntegerLiteral (positive or negative) or NullLiteral argument is a
    ///   syntax error at the argument's first byte (D16, D17). Other arguments are accepted.
    /// - Plan 0004 task 3 (CH7, DQ-5 c, section 4.5): a FloatLiteral argument of `echo`, positive
    ///   or negative (`echo(1.5)`, `echo(-1.5)`), is the same syntax error at the argument's first
    ///   byte. `typeof(1.5)` is accepted.
    ///
    /// Pre: peek() is KeywordEcho or KeywordTypeof.
    /// Throws SyntaxError as above; InternalError; std::bad_alloc.
    [[nodiscard]] ParsedExpression parsePseudoCall() {
        const Token& keyword = advance();
        if (peek().kind != TokenKind::LeftParen) {
            throw SyntaxError(keyword.location, "expected pseudo-call argument list");
        }
        const Token& leftParen = advance();

        enterNesting(leftParen.location);
        std::vector<std::unique_ptr<ASTNode>> arguments;
        std::size_t maximumArgumentHeight = 0;
        if (peek().kind != TokenKind::RightParen) {
            for (;;) {
                ParsedExpression argument = peek().kind == TokenKind::KeywordIf
                                                ? parseConditional()
                                                : parseEquality();
                maximumArgumentHeight = std::max(maximumArgumentHeight, argument.height);
                arguments.push_back(std::move(argument.node));
                if (peek().kind == TokenKind::Comma) {
                    [[maybe_unused]] const Token& comma = advance();
                    if (peek().kind == TokenKind::RightParen) {
                        leaveNesting();
                        throw SyntaxError(peek().location, "trailing comma in argument list");
                    }
                    continue;
                }
                break;
            }
        }

        [[maybe_unused]] const Token& rightParen =
            expect(TokenKind::RightParen, "expected ) after arguments");
        leaveNesting();

        if (arguments.size() != 1) {
            throw SyntaxError(keyword.location, "pseudo-call requires exactly one argument");
        }

        std::unique_ptr<ASTNode> argument = std::move(arguments.front());
        if (keyword.kind == TokenKind::KeywordEcho) {
            const NodeKind argumentKind = argument->kind();
            if (argumentKind == NodeKind::IntegerLiteral || argumentKind == NodeKind::NullLiteral ||
                argumentKind == NodeKind::BooleanLiteral ||
                argumentKind == NodeKind::FloatLiteral) {
                throw SyntaxError(argument->location(), "echo does not accept this literal");
            }
            checkExpressionHeight(maximumArgumentHeight + 1, leftParen.location);
            return ParsedExpression{
                std::make_unique<EchoCall>(keyword.location, std::move(argument)),
                maximumArgumentHeight + 1,
            };
        }

        if (keyword.kind != TokenKind::KeywordTypeof) {
            throw InternalError("Parser: invalid pseudo-call keyword");
        }
        checkExpressionHeight(maximumArgumentHeight + 1, leftParen.location);
        return ParsedExpression{
            std::make_unique<TypeofCall>(keyword.location, std::move(argument)),
            maximumArgumentHeight + 1,
        };
    }

    /// Parses a numeric pseudo-call `keyword '(' [ args ] ')'` (plan 0004 sections 4.7.1, 4.11,
    /// 5.2; P1-T3) into a NumericCall located at the keyword.
    ///
    /// Rules to implement:
    /// - The keyword picks the NumericFunction through an exhaustive mapping:
    ///   `round` is Round and `round_banker` is RoundBanker (tasks 8, 17, and 18 add the others).
    ///   Plan 0004 task 8: `round_float` is RoundFloat and `round_float_banker` is
    ///   RoundFloatBanker; isNumericPseudoFunctionKeyword, toNumericFunction, parsePrimary, and
    ///   the statement route accept both words.
    /// - A keyword not followed by `(` is the reserved-word syntax error at the keyword, as for
    ///   `echo` and `typeof` (`return round`, `typeof(round_banker)`, `f(round)`, a statement
    ///   `round`).
    /// - The argument list is one parser nesting level, exactly like a call's or `echo`'s: its
    ///   `(` goes through enterNesting, so level 257 fails at that `(`, and the level is released
    ///   on every path. A trailing comma is the existing syntax error at the `)`.
    /// - After the argument list is parsed, a count other than the function's arity (exactly one
    ///   for `round` and `round_banker`) is a syntax error at the keyword with the existing
    ///   pseudo-call message (`round()`, `round(1.5, 2)`, `round_banker()`,
    ///   `round_banker(1.5, 0)`).
    /// - Plan 0004 task 8: `round_float` and `round_float_banker` take one or two arguments
    ///   (`value`, then the optional `precision`); any other count (`round_float()`,
    ///   `round_float(1.5, 2, 3)`, `round_float_banker()`) is a syntax error at the keyword. The
    ///   second argument, if present, becomes the node's second argument.
    /// - `floor` is Floor and `ceil` is Ceil (plan 0004 section 4.9). Each takes exactly one
    ///   argument, like `round`; any other count (`floor()`, `floor(1.5, 2)`, `ceil()`) is a
    ///   syntax error at the keyword with `pseudo-call requires exactly one argument`.
    /// - `intdiv` is IntDiv (plan 0004 section 4.10). It takes exactly two arguments (`dividend`,
    ///   then `divisor`); any other count (`intdiv(1)`, `intdiv(1, 2, 3)`, `intdiv()`) is a
    ///   syntax error at the keyword with `pseudo-call requires exactly two arguments`. The
    ///   second argument becomes the node's second argument.
    /// - Argument expressions are not restricted: `round(1)`, `round(null)`, and `round("a")`
    ///   parse; their types are checked at runtime (DQ-5 b).
    ///
    /// Pre: isNumericPseudoFunctionKeyword(peek().kind).
    /// Throws SyntaxError as above and as parseExpression; InternalError; std::bad_alloc.
    [[nodiscard]] ParsedExpression parseNumericCall() {
        const Token& keyword = advance();
        const NumericFunction function = toNumericFunction(keyword.kind);
        if (peek().kind != TokenKind::LeftParen) {
            throw SyntaxError(keyword.location, "expected pseudo-call argument list");
        }
        const Token& leftParen = advance();

        enterNesting(leftParen.location);
        std::vector<std::unique_ptr<ASTNode>> arguments;
        std::size_t maximumArgumentHeight = 0;
        if (peek().kind != TokenKind::RightParen) {
            for (;;) {
                ParsedExpression argument = peek().kind == TokenKind::KeywordIf
                                                ? parseConditional()
                                                : parseEquality();
                maximumArgumentHeight = std::max(maximumArgumentHeight, argument.height);
                arguments.push_back(std::move(argument.node));
                if (peek().kind == TokenKind::Comma) {
                    [[maybe_unused]] const Token& comma = advance();
                    if (peek().kind == TokenKind::RightParen) {
                        leaveNesting();
                        throw SyntaxError(peek().location, "trailing comma in argument list");
                    }
                    continue;
                }
                break;
            }
        }

        [[maybe_unused]] const Token& rightParen =
            expect(TokenKind::RightParen, "expected ) after arguments");
        leaveNesting();

        std::size_t minimumArgumentCount = 1;
        std::size_t maximumArgumentCount = 0;
        switch (function) {
        case NumericFunction::Round:
        case NumericFunction::RoundBanker:
        case NumericFunction::Floor:
        case NumericFunction::Ceil:
            maximumArgumentCount = 1;
            break;
        case NumericFunction::RoundFloat:
        case NumericFunction::RoundFloatBanker:
            maximumArgumentCount = 2;
            break;
        case NumericFunction::IntDiv:
            minimumArgumentCount = 2;
            maximumArgumentCount = 2;
            break;
        }

        if (arguments.size() < minimumArgumentCount || arguments.size() > maximumArgumentCount) {
            if (maximumArgumentCount == 1) {
                throw SyntaxError(keyword.location, "pseudo-call requires exactly one argument");
            }
            if (minimumArgumentCount == 2) {
                throw SyntaxError(keyword.location, "pseudo-call requires exactly two arguments");
            }
            throw SyntaxError(keyword.location, "pseudo-call requires one or two arguments");
        }

        std::unique_ptr<ASTNode> secondArgument = nullptr;
        if (arguments.size() == 2) {
            secondArgument = std::move(arguments[1]);
        }

        checkExpressionHeight(maximumArgumentHeight + 1, leftParen.location);
        return ParsedExpression{
            std::make_unique<NumericCall>(keyword.location, function,
                                          std::move(arguments.front()),
                                          std::move(secondArgument)),
            maximumArgumentHeight + 1,
        };
    }

    [[nodiscard]] ParsedExpression parseCallExpression() {
        const Token& name = expect(TokenKind::Identifier, "expected callee identifier");
        auto callee = std::make_unique<Identifier>(name.location, name.text);
        const Token& leftParen = expect(TokenKind::LeftParen, "expected ( after callee");

        enterNesting(leftParen.location);
        std::vector<std::unique_ptr<ASTNode>> arguments;
        std::size_t maximumArgumentHeight = 0;
        if (peek().kind != TokenKind::RightParen) {
            for (;;) {
                ParsedExpression argument = peek().kind == TokenKind::KeywordIf
                                                ? parseConditional()
                                                : parseEquality();
                maximumArgumentHeight = std::max(maximumArgumentHeight, argument.height);
                arguments.push_back(std::move(argument.node));
                if (peek().kind == TokenKind::Comma) {
                    [[maybe_unused]] const Token& comma = advance();
                    if (peek().kind == TokenKind::RightParen) {
                        leaveNesting();
                        throw SyntaxError(peek().location, "trailing comma in argument list");
                    }
                    continue;
                }
                break;
            }
        }

        [[maybe_unused]] const Token& rightParen =
            expect(TokenKind::RightParen, "expected ) after arguments");
        leaveNesting();
        checkExpressionHeight(maximumArgumentHeight + 1, leftParen.location);
        return ParsedExpression{
            std::make_unique<CallExpr>(std::move(callee), std::move(arguments)),
            maximumArgumentHeight + 1,
        };
    }

    // ---------------------------------------------------------------------------------------------
    // Plan 0003 task 3 (§4.4, §4.12, §4.14.2, §5.2, §6.1). The functions below implement the
    // plan 0003 grammar and §5.2 syntax errors. Structure (architecture decisions §2.3, §6):
    // one parse function per precedence level, each delegating to the next tighter level, so a
    // later plan can insert levels 1–4, 6–8, and 10–12 without restructuring:
    //     parseExpression (`expression := equality`) → parseEquality → parseUnary → parsePrimary.
    // parseExpression keeps its name and call sites (return value, call and pseudo-call arguments)
    // and also parses declaration initializers and assignment right-hand sides; its current body
    // (the plan 0002 `primary` alternatives) becomes parsePrimary.
    // ---------------------------------------------------------------------------------------------

    /// The parts shared by `letDecl` and `constDecl` (§4.4), at module level and in function
    /// scope. The caller builds a LetDecl or ConstDecl from them, with `std::make_unique` in a
    /// block or `std::make_shared<const ConstDecl>` for a module item (§4.14.2).
    struct VariableDeclarationParts {
        /// Location of the `let` or `const` keyword (`initializer required` is reported there).
        SourceLocation keywordLocation{};
        /// The declared name's token text; a view into the source buffer through the token, copied
        /// by the node constructor (§4.14.2, "Name storage").
        std::string_view name{};
        /// Location of the declared name.
        SourceLocation nameLocation{};
        /// The declared type (§4.3: including `Boolean`, `Symbol`, `?Boolean`, `?Symbol`).
        DeclaredType type{TypeName::Null, false};
        /// The initializer after `=`, or null if there is no `=`.
        std::unique_ptr<ASTNode> initializer{};
    };

    /// Parses one `moduleItem := functionDecl | constDecl | symbolDecl` (§4.4, §4.14.2; D13).
    ///
    /// Rules to implement:
    /// - `function` → parseFunctionDecl. `const` → parseVariableDeclarationParts, then
    ///   `std::make_shared<const ConstDecl>`. `symbol` → parseSymbolDeclarationName, then
    ///   `std::make_shared<const SymbolDecl>` located at the name.
    /// - `let` at module level is a syntax error at `let` (C7, §5.2). Any other token is a syntax
    ///   error at that token (`return 1` keeps its plan 0001 location).
    /// - A module-level initializer is not inside a block, so it is parsed at nesting level 0
    ///   (§6.1): a chain of 256 operators is accepted, and the 257th operator is the error.
    ///
    /// parseProgram appends each result to the Program in source order; the result is never null
    /// and its kind() is FunctionDecl, ConstDecl, or SymbolDecl (the §4.14.2 invariant).
    /// Pre: peek() is not EndOfInput.
    /// Throws SyntaxError as above and as the called parse functions; InternalError;
    /// std::bad_alloc.
    [[nodiscard]] ModuleItem parseModuleItem() {
        blockLevel_ = nesting_;
        if (peek().kind == TokenKind::KeywordFunction) {
            return parseFunctionDecl();
        }
        if (peek().kind == TokenKind::KeywordConst) {
            VariableDeclarationParts parts = parseVariableDeclarationParts();
            return std::make_shared<const ConstDecl>(parts.keywordLocation, parts.name,
                                                     parts.nameLocation, parts.type,
                                                     std::move(parts.initializer));
        }
        if (peek().kind == TokenKind::KeywordSymbol) {
            const Token& nameToken = parseSymbolDeclarationName();
            return std::make_shared<const SymbolDecl>(nameToken.location, nameToken.text);
        }
        rejectMinusMinus(peek());
        throw SyntaxError(peek().location, "invalid module item");
    }

    /// Parses `( 'let' | 'const' ) IDENT ':' typeName [ '=' expression ] NEWLINE` (§4.4, §4.6,
    /// §4.7), including the NEWLINE.
    ///
    /// Rules to implement (§5.2; each error is at the token where the missing part is expected):
    /// - The name must be an Identifier; a reserved word (including the plan 0003 words) is an
    ///   error at the word (T3-LEX-3). Then `:`, then a type through parseDeclaredType (which
    ///   gains `Boolean`, `Symbol`, `?Boolean`, `?Symbol`, `Float`, and `?Float`; `? Boolean`
    ///   fails at `?`, `?null` at `null`, as plan 0002 for parameters).
    /// - After the type, either NEWLINE (no initializer) or `=` followed by an expression; an `=`
    ///   with no expression is an error at the token after it. A further `=` after the
    ///   initializer is an error at that `=` (D7, `let x: Integer = y = 1`).
    /// - A missing initializer is not a syntax error (`initializer required` is a declaration
    ///   error, §5.3).
    ///
    /// Pre: peek() is KeywordLet or KeywordConst.
    /// Throws SyntaxError as above; InternalError; std::bad_alloc.
    [[nodiscard]] VariableDeclarationParts parseVariableDeclarationParts() {
        if (peek().kind != TokenKind::KeywordLet && peek().kind != TokenKind::KeywordConst) {
            throw InternalError("Parser: expected let or const");
        }
        const Token& keywordToken = advance();
        const Token& nameToken = expect(TokenKind::Identifier, "expected declaration name");
        [[maybe_unused]] const Token& colon = expect(TokenKind::Colon, "expected :");
        const DeclaredType type = parseDeclaredType("expected type");

        std::unique_ptr<ASTNode> initializer;
        if (peek().kind == TokenKind::Assign) {
            [[maybe_unused]] const Token& assign = advance();
            initializer = parseExpression();
            rejectMinusMinus(peek());
            if (peek().kind == TokenKind::Assign) {
                throw SyntaxError(peek().location, "expected newline");
            }
        }

        [[maybe_unused]] const Token& newline = expect(TokenKind::Newline, "expected newline");
        return VariableDeclarationParts{keywordToken.location, nameToken.text, nameToken.location,
                                        type, std::move(initializer)};
    }

    /// Parses `'symbol' IDENT NEWLINE` (§4.4, §4.9), including the NEWLINE, and returns the name
    /// token. The caller builds a SymbolDecl located at the name (as a block statement or, at
    /// module level, with `std::make_shared<const SymbolDecl>`).
    ///
    /// Rules to implement (§5.2): `symbol` without a name is an error at the token where the name
    /// is expected; a reserved word as the name is an error at the word; anything other than
    /// NEWLINE after the name (`symbol x = 1` at `=`, T3-SYM-5; `symbol x: Symbol` at `:`) is an
    /// error at that token.
    ///
    /// Pre: peek() is KeywordSymbol.
    /// Throws SyntaxError as above; InternalError.
    [[nodiscard]] const Token& parseSymbolDeclarationName() {
        [[maybe_unused]] const Token& symbolKeyword =
            expect(TokenKind::KeywordSymbol, "expected symbol");
        const Token& nameToken = expect(TokenKind::Identifier, "expected symbol name");
        [[maybe_unused]] const Token& newline = expect(TokenKind::Newline, "expected newline");
        return nameToken;
    }

    /// Parses `assignStmt := IDENT '=' expression NEWLINE` (§4.4, §4.8; D7) into an AssignStmt
    /// located at the target name, including the NEWLINE.
    ///
    /// Rules to implement: parseStatement dispatches here when an identifier at statement start
    /// is followed by `=` (a following `(` is a call; any other token is a syntax error at that
    /// token, §5.2). The right-hand side is one expression; a missing expression (`a = = b`) is
    /// an error at the token where it is expected, and a second `=` after it (`a = b = 1`) is an
    /// error at that `=`.
    ///
    /// Pre: peek() is Identifier and peek(1) is Assign.
    /// Throws SyntaxError as above; InternalError; std::bad_alloc.
    [[nodiscard]] std::unique_ptr<ASTNode> parseAssignStatement() {
        const Token& nameToken = expect(TokenKind::Identifier, "expected assignment target");
        [[maybe_unused]] const Token& assign = expect(TokenKind::Assign, "expected =");
        std::unique_ptr<ASTNode> value = parseExpression();
        rejectMinusMinus(peek());
        if (peek().kind == TokenKind::Assign) {
            throw SyntaxError(peek().location, "expected newline");
        }
        [[maybe_unused]] const Token& newline = expect(TokenKind::Newline, "expected newline");
        return std::make_unique<AssignStmt>(nameToken.location, nameToken.text, std::move(value));
    }

    /// Parses `equality := additive { ( '==' | '!=' ) additive }` (§4.4, §4.11.2, §4.11.3,
    /// §4.12; D16) into a left-associative chain of BinaryExpr nodes (`Equal` or `NotEqual`), each
    /// located at its left operand with operatorLocation at its operator token.
    ///
    /// Rules to implement (§6.1):
    /// - Iterative: one loop and a counter, never one C++ frame per operator, so a
    ///   100,000-operator chain fails with the nesting syntax error, not a stack overflow.
    /// - Each operator adds one nesting level through enterNesting at the operator's location,
    ///   before its right operand is parsed; the levels are released when the chain ends (also on
    ///   the error path). Level 257 is a syntax error at the operator that would open it.
    /// - An operator with no following operand (end of line, `)`, `,`, `=`) is an error at the
    ///   token where the operand is expected; `=` is never part of an expression (D7).
    ///
    /// Throws SyntaxError as above and as parseAdditive; InternalError; std::bad_alloc.
    [[nodiscard]] ParsedExpression parseEquality() {
        ParsedExpression left = parseComparison();
        if (peek().kind != TokenKind::EqualEqual && peek().kind != TokenKind::BangEqual) {
            return left;
        }

        std::size_t openedLevels = 0;
        try {
            while (peek().kind == TokenKind::EqualEqual || peek().kind == TokenKind::BangEqual) {
                const Token& operatorToken = advance();
                checkExpressionHeight(left.height + 1, operatorToken.location);
                enterNesting(operatorToken.location);
                ++openedLevels;
                ParsedExpression right = parseComparison();
                const std::size_t expressionHeight = 1 + std::max(left.height, right.height);
                checkExpressionHeight(expressionHeight, operatorToken.location);
                const BinaryOperator op = operatorToken.kind == TokenKind::EqualEqual
                                              ? BinaryOperator::Equal
                                              : BinaryOperator::NotEqual;
                left = ParsedExpression{
                    std::make_unique<BinaryExpr>(op, operatorToken.location, std::move(left.node),
                                                 std::move(right.node)),
                    expressionHeight,
                };
            }
        } catch (...) {
            for (std::size_t index = 0; index < openedLevels; ++index) {
                leaveNesting();
            }
            throw;
        }
        for (std::size_t index = 0; index < openedLevels; ++index) {
            leaveNesting();
        }
        return left;
    }

    /// Parses `comparison := additive [ ( '<' | '<=' | '>' | '>=' ) additive ]` into at most one
    /// BinaryExpr (`Less`, `LessEqual`, `Greater`, or `GreaterEqual`), located at its left operand
    /// with operatorLocation at its operator token. Comparison binds tighter than equality and
    /// looser than additive, so `i + 1 < n * 2` is `(i + 1) < (n * 2)` and `a < b == c` is
    /// `(a < b) == c`. A parenthesized comparison is an ordinary operand, so `(a < b) < c` parses.
    ///
    /// Contract:
    /// - Non-associative: a comparison operator that directly follows a complete comparison is
    ///   `comparison operators cannot be chained` at that second operator (`a < b < c`,
    ///   `a <= b > c`).
    /// - The operator enters one nesting level at its token before its right operand is parsed;
    ///   the level is released on every path, including the error path. An operator that would
    ///   open level 257 is `nesting exceeds parser limit` at that operator.
    /// - Tree height: before the right operand is parsed, a left operand whose height plus one
    ///   breaks the height rule is `nesting exceeds parser limit` at the operator; after it is
    ///   parsed, the new node's height (one plus the taller operand) is checked at the operator.
    /// - An operator with no following operand is `invalid expression` at the token where the
    ///   operand is expected (the newline, `)`, `,`, or another operator). An ungrouped ternary
    ///   right operand (`a < if c then 1 else 2`) is `invalid expression` at the `if`.
    ///
    /// @return The comparison, or the single additive operand when no comparison operator follows
    ///         it, with its tree height.
    /// @throws SyntaxError as above and as parseAdditive; InternalError; std::bad_alloc.
    [[nodiscard]] ParsedExpression parseComparison() {
        ParsedExpression left = parseAdditive();
        if (peek().kind != TokenKind::Less && peek().kind != TokenKind::LessEqual &&
            peek().kind != TokenKind::Greater && peek().kind != TokenKind::GreaterEqual) {
            return left;
        }

        const Token& operatorToken = advance();
        checkExpressionHeight(left.height + 1, operatorToken.location);
        enterNesting(operatorToken.location);
        ParsedExpression right;
        try {
            right = parseAdditive();
        } catch (...) {
            leaveNesting();
            throw;
        }
        leaveNesting();

        const std::size_t expressionHeight = 1 + std::max(left.height, right.height);
        checkExpressionHeight(expressionHeight, operatorToken.location);

        BinaryOperator op = BinaryOperator::Less;
        switch (operatorToken.kind) {
        case TokenKind::Less:
            op = BinaryOperator::Less;
            break;
        case TokenKind::LessEqual:
            op = BinaryOperator::LessEqual;
            break;
        case TokenKind::Greater:
            op = BinaryOperator::Greater;
            break;
        case TokenKind::GreaterEqual:
            op = BinaryOperator::GreaterEqual;
            break;
        case TokenKind::Identifier:
        case TokenKind::IntegerLiteral:
        case TokenKind::FloatLiteral:
        case TokenKind::StringLiteral:
        case TokenKind::LeftParen:
        case TokenKind::RightParen:
        case TokenKind::Colon:
        case TokenKind::Comma:
        case TokenKind::Minus:
        case TokenKind::MinusMinus:
        case TokenKind::Plus:
        case TokenKind::Star:
        case TokenKind::StarStar:
        case TokenKind::Slash:
        case TokenKind::Percent:
        case TokenKind::Question:
        case TokenKind::Bang:
        case TokenKind::Assign:
        case TokenKind::EqualEqual:
        case TokenKind::BangEqual:
        case TokenKind::Dot:
        case TokenKind::Newline:
        case TokenKind::Indent:
        case TokenKind::Dedent:
        case TokenKind::EndOfInput:
        case TokenKind::KeywordFunction:
        case TokenKind::KeywordReturn:
        case TokenKind::KeywordNull:
        case TokenKind::KeywordPass:
        case TokenKind::TypeInteger:
        case TokenKind::TypeString:
        case TokenKind::TypeFunction:
        case TokenKind::TypeObject:
        case TokenKind::TypeImmutableObject:
        case TokenKind::TypeNullObject:
        case TokenKind::TypeUnsignedInteger:
        case TokenKind::TypeFloat:
        case TokenKind::KeywordIf:
        case TokenKind::KeywordElseif:
        case TokenKind::KeywordElse:
        case TokenKind::KeywordClass:
        case TokenKind::KeywordExtends:
        case TokenKind::KeywordImplements:
        case TokenKind::KeywordInterface:
        case TokenKind::KeywordMixin:
        case TokenKind::KeywordWith:
        case TokenKind::KeywordExport:
        case TokenKind::KeywordImport:
        case TokenKind::KeywordNot:
        case TokenKind::KeywordGoto:
        case TokenKind::KeywordIsa:
        case TokenKind::KeywordEcho:
        case TokenKind::KeywordTypeof:
        case TokenKind::KeywordLet:
        case TokenKind::KeywordConst:
        case TokenKind::KeywordTrue:
        case TokenKind::KeywordFalse:
        case TokenKind::KeywordSymbol:
        case TokenKind::TypeBoolean:
        case TokenKind::TypeSymbol:
        case TokenKind::KeywordRound:
        case TokenKind::KeywordRoundBanker:
        case TokenKind::KeywordRoundFloat:
        case TokenKind::KeywordRoundFloatBanker:
        case TokenKind::KeywordFloor:
        case TokenKind::KeywordCeil:
        case TokenKind::KeywordIntdiv:
        case TokenKind::KeywordThen:
        case TokenKind::KeywordWhile:
        case TokenKind::KeywordBound:
            throw InternalError("Parser: invalid comparison operator");
        }

        if (peek().kind == TokenKind::Less || peek().kind == TokenKind::LessEqual ||
            peek().kind == TokenKind::Greater || peek().kind == TokenKind::GreaterEqual) {
            throw SyntaxError(peek().location, "comparison operators cannot be chained");
        }

        return ParsedExpression{
            std::make_unique<BinaryExpr>(op, operatorToken.location, std::move(left.node),
                                         std::move(right.node)),
            expressionHeight,
        };
    }

    /// Parses `additive := multiplicative { ( '+' | '-' | '.' ) multiplicative }` into a
    /// left-associative chain of BinaryExpr nodes (`Add`, `Subtract`, or `Concatenate`), each
    /// located at its left operand with operatorLocation at its operator token. A `Minus` token
    /// here always follows a complete operand, so it is binary subtraction. `+`, `-`, and `.`
    /// share one precedence level, so `"a" . "b" + 1` is `("a" . "b") + 1`.
    ///
    /// Contract:
    /// - Iterative: one loop, never one C++ frame per operator, so a 100,000-operator chain fails
    ///   with the nesting syntax error, not a stack overflow.
    /// - Each operator enters one nesting level at its token before its right operand is parsed;
    ///   the levels are released when the chain ends, also on the error path. The operator that
    ///   would open level 257 is `nesting exceeds parser limit` at that operator.
    /// - Tree height: before the right operand is parsed, a left operand whose height plus one
    ///   breaks the height rule is `nesting exceeds parser limit` at the operator; after it is
    ///   parsed, the new node's height (one plus the taller operand) is checked at the operator.
    /// - An operator with no following operand is `invalid expression` at the token where the
    ///   operand is expected (the newline, `)`, `,`, or another operator).
    ///
    /// @return The chain, or the single multiplicative operand when no `+`, `-`, or `.` follows
    ///         it, with its tree height.
    /// @throws SyntaxError as above and as parseMultiplicative; InternalError; std::bad_alloc.
    [[nodiscard]] ParsedExpression parseAdditive() {
        ParsedExpression left = parseMultiplicative();
        if (peek().kind != TokenKind::Plus && peek().kind != TokenKind::Minus &&
            peek().kind != TokenKind::Dot) {
            return left;
        }

        std::size_t openedLevels = 0;
        try {
            while (peek().kind == TokenKind::Plus || peek().kind == TokenKind::Minus ||
                   peek().kind == TokenKind::Dot) {
                const Token& operatorToken = advance();
                checkExpressionHeight(left.height + 1, operatorToken.location);
                enterNesting(operatorToken.location);
                ++openedLevels;
                ParsedExpression right = parseMultiplicative();
                const std::size_t expressionHeight = 1 + std::max(left.height, right.height);
                checkExpressionHeight(expressionHeight, operatorToken.location);
                BinaryOperator op = BinaryOperator::Add;
                switch (operatorToken.kind) {
                case TokenKind::Plus:
                    op = BinaryOperator::Add;
                    break;
                case TokenKind::Minus:
                    op = BinaryOperator::Subtract;
                    break;
                case TokenKind::Dot:
                    op = BinaryOperator::Concatenate;
                    break;
                default:
                    throw InternalError("Parser: invalid additive operator");
                }
                left = ParsedExpression{
                    std::make_unique<BinaryExpr>(op, operatorToken.location, std::move(left.node),
                                                 std::move(right.node)),
                    expressionHeight,
                };
            }
        } catch (...) {
            for (std::size_t index = 0; index < openedLevels; ++index) {
                leaveNesting();
            }
            throw;
        }
        for (std::size_t index = 0; index < openedLevels; ++index) {
            leaveNesting();
        }
        return left;
    }

    /// Parses `multiplicative := unary { ( '*' | '/' | '%' ) unary }` into a left-associative
    /// chain of BinaryExpr nodes (`Multiply`, `Divide`, or `Remainder`), each located at its left
    /// operand with operatorLocation at its operator token.
    ///
    /// Contract: the same as parseAdditive (an iterative loop; one nesting level per operator,
    /// released on every path; the tree-height checks at the operator; a missing operand is
    /// `invalid expression` where the operand is expected), with parseUnary operands.
    ///
    /// @return The chain, or the single unary operand when no `*`, `/`, or `%` follows it, with
    ///         its tree height.
    /// @throws SyntaxError as above and as parseUnary; InternalError; std::bad_alloc.
    [[nodiscard]] ParsedExpression parseMultiplicative() {
        ParsedExpression left = parseUnary();
        if (peek().kind != TokenKind::Star && peek().kind != TokenKind::Slash &&
            peek().kind != TokenKind::Percent) {
            return left;
        }

        std::size_t openedLevels = 0;
        try {
            while (peek().kind == TokenKind::Star || peek().kind == TokenKind::Slash ||
                   peek().kind == TokenKind::Percent) {
                const Token& operatorToken = advance();
                checkExpressionHeight(left.height + 1, operatorToken.location);
                enterNesting(operatorToken.location);
                ++openedLevels;
                ParsedExpression right = parseUnary();
                const std::size_t expressionHeight = 1 + std::max(left.height, right.height);
                checkExpressionHeight(expressionHeight, operatorToken.location);
                BinaryOperator op = BinaryOperator::Multiply;
                switch (operatorToken.kind) {
                case TokenKind::Star:
                    op = BinaryOperator::Multiply;
                    break;
                case TokenKind::Slash:
                    op = BinaryOperator::Divide;
                    break;
                case TokenKind::Percent:
                    op = BinaryOperator::Remainder;
                    break;
                default:
                    throw InternalError("Parser: invalid multiplicative operator");
                }
                left = ParsedExpression{
                    std::make_unique<BinaryExpr>(op, operatorToken.location, std::move(left.node),
                                                 std::move(right.node)),
                    expressionHeight,
                };
            }
        } catch (...) {
            for (std::size_t index = 0; index < openedLevels; ++index) {
                leaveNesting();
            }
            throw;
        }
        for (std::size_t index = 0; index < openedLevels; ++index) {
            leaveNesting();
        }
        return left;
    }

    /// Whether the tokens at the current position start a cast (`castStart`): a `(` directly
    /// followed by a type-word token or by `?`. Every other `(` in operand position opens a group
    /// as before, so `(null)`, `(1)`, and `(x)` are groups. The predicate only looks ahead; it
    /// consumes no token and does not judge the cast type: `(?Integer) x` and `(Object) x` start
    /// a cast that is then rejected with `invalid cast type` at the `?` or the `Object`.
    ///
    /// @return `true` when peek() is LeftParen and peek(1) is a type-word token or Question;
    ///         otherwise `false`.
    /// @throws Nothing beyond peek().
    [[nodiscard]] bool isCastStart() const {
        return peek().kind == TokenKind::LeftParen &&
               (isCastTypeWordToken(peek(1).kind) || peek(1).kind == TokenKind::Question);
    }

    /// Parses the cast type token after a cast-start `(` and returns the target type.
    ///
    /// Pre: isCastStart() is true and the `(` has been consumed.
    /// @return The cast target type; TypeName::Null for `NullObject` (plan 0005 section 4.10).
    /// @throws SyntaxError at `?`, `Object`, or any unsupported type word with
    ///         `invalid cast type`; InternalError if the token after `(` is not a cast-start
    ///         token.
    [[nodiscard]] TypeName parseCastType() {
        if (peek().kind == TokenKind::Question || peek().kind == TokenKind::TypeObject) {
            throw SyntaxError(peek().location, "invalid cast type");
        }

        if (!isCastTypeWordToken(peek().kind)) {
            throw InternalError("Parser: expected cast type token");
        }

        const Token& typeToken = advance();
        switch (typeToken.kind) {
        case TokenKind::TypeInteger:
            return TypeName::Integer;
        case TokenKind::TypeFloat:
            return TypeName::Float;
        case TokenKind::TypeString:
            return TypeName::String;
        case TokenKind::TypeBoolean:
            return TypeName::Boolean;
        case TokenKind::TypeSymbol:
            return TypeName::Symbol;
        case TokenKind::TypeFunction:
            return TypeName::Function;
        case TokenKind::TypeNullObject:
            // Plan 0005 section 4.10, `NullObject` cast: the result is `null`, so the target is
            // the `null` type.
            return TypeName::Null;
        case TokenKind::TypeImmutableObject:
        case TokenKind::TypeUnsignedInteger:
        case TokenKind::TypeObject:
            throw SyntaxError(typeToken.location, "invalid cast type");
        case TokenKind::Identifier:
        case TokenKind::IntegerLiteral:
        case TokenKind::FloatLiteral:
        case TokenKind::StringLiteral:
        case TokenKind::LeftParen:
        case TokenKind::RightParen:
        case TokenKind::Colon:
        case TokenKind::Comma:
        case TokenKind::Minus:
        case TokenKind::MinusMinus:
        case TokenKind::Plus:
        case TokenKind::Star:
        case TokenKind::StarStar:
        case TokenKind::Slash:
        case TokenKind::Percent:
        case TokenKind::Question:
        case TokenKind::Bang:
        case TokenKind::Assign:
        case TokenKind::EqualEqual:
        case TokenKind::BangEqual:
        case TokenKind::Less:
        case TokenKind::LessEqual:
        case TokenKind::Greater:
        case TokenKind::GreaterEqual:
        case TokenKind::Dot:
        case TokenKind::Newline:
        case TokenKind::Indent:
        case TokenKind::Dedent:
        case TokenKind::EndOfInput:
        case TokenKind::KeywordFunction:
        case TokenKind::KeywordReturn:
        case TokenKind::KeywordNull:
        case TokenKind::KeywordPass:
        case TokenKind::KeywordIf:
        case TokenKind::KeywordElseif:
        case TokenKind::KeywordElse:
        case TokenKind::KeywordClass:
        case TokenKind::KeywordExtends:
        case TokenKind::KeywordImplements:
        case TokenKind::KeywordInterface:
        case TokenKind::KeywordMixin:
        case TokenKind::KeywordWith:
        case TokenKind::KeywordExport:
        case TokenKind::KeywordImport:
        case TokenKind::KeywordNot:
        case TokenKind::KeywordGoto:
        case TokenKind::KeywordIsa:
        case TokenKind::KeywordEcho:
        case TokenKind::KeywordTypeof:
        case TokenKind::KeywordLet:
        case TokenKind::KeywordConst:
        case TokenKind::KeywordTrue:
        case TokenKind::KeywordFalse:
        case TokenKind::KeywordSymbol:
        case TokenKind::KeywordRound:
        case TokenKind::KeywordRoundBanker:
        case TokenKind::KeywordRoundFloat:
        case TokenKind::KeywordRoundFloatBanker:
        case TokenKind::KeywordFloor:
        case TokenKind::KeywordCeil:
        case TokenKind::KeywordIntdiv:
        case TokenKind::KeywordThen:
        case TokenKind::KeywordWhile:
        case TokenKind::KeywordBound:
            throw InternalError("Parser: invalid cast type token");
        }
        throw InternalError("Parser: invalid cast type token");
    }

    /// Parses `unary := '!' notOperand | negation | power`, with `notOperand := negation | power`,
    /// `negation := '-' negOperand`, and `negOperand := '!' notOperand | negation | primary`.
    /// Returns a UnaryExpr (`Not` for `!`, `Negate` for a `Minus` token) located at its operator
    /// token, or the power when no prefix operator starts the operand. The operand of `!` is a
    /// whole `power`, so `!a ** b` is `!(a ** b)`; the operand of a unary minus is never the base
    /// of an ungrouped `**`, so `-!x ** 2` is `-(!(x ** 2))`.
    ///
    /// Contract:
    /// - A run of prefix operators (`!` and `-` in any order) is read with one loop, never with
    ///   one C++ frame per operator: each operator enters one nesting level through enterNesting
    ///   at its token, then the innermost operand is parsed, then the nodes are built from the
    ///   inside out; every level is released when the run ends, also on the error path. The
    ///   operator that would open level 257 is `nesting exceeds parser limit` at that operator,
    ///   so a line of 100,000 space-separated `-` fails at the 256th or 257th `-` with no stack
    ///   overflow.
    /// - Tree height: each node's height is one plus its operand's height, checked at its `!` or
    ///   `-` through checkExpressionHeight.
    /// - `!` directly followed by another `!` (`!!x`, `! !x`, `-!!b`) is a syntax error at the
    ///   second `!` with the message `repeated ! is not allowed`. This is checked before any
    ///   further token is consumed, so a run of 100,000 `!` fails at the second one.
    /// - A `primary` that is the operand of a unary minus and is directly followed by a `**`
    ///   token is a syntax error at the last unary `-` before it, with the message `unary minus
    ///   cannot be applied to the base of **; use parentheses, as in -(x ** 2) or (-x) ** 2`
    ///   (`-x ** 2`, `- 2 ** 2`, `-(x) ** 2`, `!-x ** 2`; at the second `-` of `- -x ** 2`).
    ///   When that `primary` is a negative literal token (`- -2 ** 2`), the negative-literal-base
    ///   error is reported instead, at the literal's `-`.
    /// - A prefix operator with no following operand is `invalid expression` at the token where
    ///   the operand is expected (the newline for `return -` at the end of a line or file, the
    ///   `)` for `f(-)`, the `+` for `- +1`). A `MinusMinus` token in operand position is
    ///   rejected as described at rejectMinusMinus.
    ///
    /// @return The operand expression with its tree height.
    /// @throws SyntaxError as above and as parsePower and parsePrimary; InternalError;
    ///         std::bad_alloc.
    [[nodiscard]] ParsedExpression parseUnary() {
        if (peek().kind != TokenKind::Bang && peek().kind != TokenKind::Minus &&
            !isCastStart()) {
            return parsePower();
        }

        enum class PrefixOperatorKind {
            Not,
            Negate,
            Cast,
        };
        struct PrefixOperator {
            SourceLocation location{};
            PrefixOperatorKind kind{PrefixOperatorKind::Not};
            TypeName castType{TypeName::Integer};
        };

        std::vector<PrefixOperator> prefixes;
        std::size_t openedLevels = 0;
        ParsedExpression operand;
        try {
            while (peek().kind == TokenKind::Bang || peek().kind == TokenKind::Minus ||
                   isCastStart()) {
                if (peek().kind == TokenKind::Bang || peek().kind == TokenKind::Minus) {
                    const Token& operatorToken = advance();
                    if (operatorToken.kind == TokenKind::Bang &&
                        peek().kind == TokenKind::Bang) {
                        throw SyntaxError(peek().location, "repeated ! is not allowed");
                    }
                    enterNesting(operatorToken.location);
                    ++openedLevels;
                    prefixes.push_back(PrefixOperator{
                        operatorToken.location,
                        operatorToken.kind == TokenKind::Bang ? PrefixOperatorKind::Not
                                                               : PrefixOperatorKind::Negate,
                    });
                    continue;
                }

                const Token& leftParen = advance();
                enterNesting(leftParen.location);
                ++openedLevels;
                const TypeName castType = parseCastType();
                [[maybe_unused]] const Token& close =
                    expect(TokenKind::RightParen, "expected ) after cast type");
                prefixes.push_back(
                    PrefixOperator{leftParen.location, PrefixOperatorKind::Cast, castType});
            }

            if (prefixes.back().kind != PrefixOperatorKind::Negate) {
                operand = parsePower();
            } else {
                const Token& operandToken = peek();
                rejectMinusMinus(operandToken);
                const bool negativeLiteral =
                    (operandToken.kind == TokenKind::IntegerLiteral ||
                     operandToken.kind == TokenKind::FloatLiteral) &&
                    !operandToken.text.empty() &&
                    operandToken.text.front() == static_cast<char>(45);
                const SourceLocation operandLocation = operandToken.location;
                operand = parsePrimary();
                if (peek().kind == TokenKind::StarStar) {
                    if (negativeLiteral) {
                        throw SyntaxError(operandLocation,
                                          "negative literal cannot be the base of **; "
                                          "use parentheses, as in (-2) ** 2");
                    }
                    throw SyntaxError(prefixes.back().location,
                                      "unary minus cannot be applied to the base of **; "
                                      "use parentheses, as in -(x ** 2) or (-x) ** 2");
                }
            }

            for (std::size_t index = prefixes.size(); index > 0; --index) {
                const PrefixOperator& prefix = prefixes[index - 1];
                const SourceLocation operatorLocation = prefix.location;
                const std::size_t expressionHeight = operand.height + 1;
                checkExpressionHeight(expressionHeight, operatorLocation);
                if (prefix.kind == PrefixOperatorKind::Cast) {
                    operand = ParsedExpression{
                        std::make_unique<CastExpr>(operatorLocation, prefix.castType,
                                                   std::move(operand.node)),
                        expressionHeight,
                    };
                } else {
                    operand = ParsedExpression{
                        std::make_unique<UnaryExpr>(
                            operatorLocation,
                            prefix.kind == PrefixOperatorKind::Not ? UnaryOperator::Not
                                                                   : UnaryOperator::Negate,
                            std::move(operand.node)),
                        expressionHeight,
                    };
                }
            }
        } catch (...) {
            for (std::size_t index = 0; index < openedLevels; ++index) {
                leaveNesting();
            }
            throw;
        }

        for (std::size_t index = 0; index < openedLevels; ++index) {
            leaveNesting();
        }
        return operand;
    }

    /// Parses `power := primary [ '**' exponent ]` with `exponent := '-' expOperand | power` into
    /// a right-associative chain of BinaryExpr nodes (`Power`), each located at its left operand
    /// with operatorLocation at its `**` token: `a ** b ** c` is `a ** (b ** c)`.
    ///
    /// Contract:
    /// - Iterative: the chain's operands and `**` tokens are read with one loop and the
    ///   right-nested tree is then built from the right end, never with one C++ frame per `**`,
    ///   so a 100,000-operator chain fails with the nesting syntax error, not a stack overflow.
    /// - Each `**` enters one nesting level at its token before its right operand is parsed; the
    ///   levels are released when the chain ends, also on the error path. The `**` that would
    ///   open level 257 is `nesting exceeds parser limit` at that `**`.
    /// - Tree height: before the right operand of a `**` is parsed, an operand to its left whose
    ///   height plus one breaks the height rule is `nesting exceeds parser limit` at that `**`;
    ///   while the tree is built, each new node's height (one plus the taller operand) is checked
    ///   at its `**`.
    /// - An operand is a `primary`, so the right operand of `**` can't start with `!`: `2 ** !b`
    ///   and `1 ** ** 2` are `invalid expression` at the token where the operand is expected.
    ///   A right operand that starts with a `Minus` token is a negated exponent, parsed by
    ///   parseNegatedExponent; it ends the chain (`2 ** -x` is `2 ** (-x)`).
    /// - A negative literal token (`Integer` or `Float`) directly followed by a `**` token, as
    ///   the base or as an exponent's base, is a syntax error at the literal's `-` with the
    ///   message `negative literal cannot be the base of **; use parentheses, as in (-2) ** 2`.
    ///   A group ends the literal's reach: `(-2) ** 2` is valid and `(-2 ** 2)` is the error.
    ///
    /// @return The chain, or the single primary when no `**` follows it, with its tree height.
    /// @throws SyntaxError as above and as parsePrimary; InternalError; std::bad_alloc.
    [[nodiscard]] ParsedExpression parsePower() {
        const auto parseOperand = [this]() {
            const Token& token = peek();
            if (token.kind == TokenKind::LeftParen && isCastStart()) {
                throw SyntaxError(token.location, "invalid expression");
            }
            rejectMinusMinus(token);
            const bool negativeLiteral =
                (token.kind == TokenKind::IntegerLiteral ||
                 token.kind == TokenKind::FloatLiteral) &&
                !token.text.empty() && token.text.front() == static_cast<char>(45);
            const SourceLocation tokenLocation = token.location;
            ParsedExpression operand = parsePrimary();
            if (negativeLiteral && peek().kind == TokenKind::StarStar) {
                throw SyntaxError(tokenLocation,
                                  "negative literal cannot be the base of **; "
                                  "use parentheses, as in (-2) ** 2");
            }
            return operand;
        };

        std::vector<ParsedExpression> operands;
        std::vector<SourceLocation> operators;
        operands.push_back(parseOperand());
        if (peek().kind != TokenKind::StarStar) {
            return std::move(operands.front());
        }

        std::size_t openedLevels = 0;
        ParsedExpression result;
        try {
            while (peek().kind == TokenKind::StarStar) {
                const Token& operatorToken = advance();
                checkExpressionHeight(operands.back().height + 1, operatorToken.location);
                enterNesting(operatorToken.location);
                ++openedLevels;
                operators.push_back(operatorToken.location);
                if (peek().kind == TokenKind::Minus) {
                    operands.push_back(parseNegatedExponent());
                } else {
                    operands.push_back(parseOperand());
                }
            }

            result = std::move(operands.back());
            for (std::size_t index = operators.size(); index > 0; --index) {
                ParsedExpression left = std::move(operands[index - 1]);
                const std::size_t height = 1 + std::max(left.height, result.height);
                checkExpressionHeight(height, operators[index - 1]);
                result = ParsedExpression{
                    std::make_unique<BinaryExpr>(BinaryOperator::Power, operators[index - 1],
                                                 std::move(left.node), std::move(result.node)),
                    height,
                };
            }
        } catch (...) {
            for (std::size_t index = 0; index < openedLevels; ++index) {
                leaveNesting();
            }
            throw;
        }

        for (std::size_t index = 0; index < openedLevels; ++index) {
            leaveNesting();
        }
        return result;
    }

    /// Parses the `'-' expOperand` alternative of `exponent`, with
    /// `expOperand := '-' expOperand | primary`: the right operand of a `**` that starts with a
    /// `Minus` token. Returns nested UnaryExpr (`Negate`) nodes, each located at its `-`, around
    /// the `primary`: `2 ** -x` is `2 ** (-x)` and `2 ** - -x` is `2 ** (-(-x))`.
    ///
    /// Contract:
    /// - The run of `-` tokens is read with a loop, never with one C++ frame per `-`: each `-`
    ///   enters one nesting level through enterNesting at its token, the levels are released when
    ///   the operand is complete, also on the error path, and the nodes are built from the
    ///   inside out. Each node's height is one plus its operand's height, checked at its `-`.
    /// - A `primary` directly followed by a `**` token is a syntax error at the last `-` before
    ///   it, with the message `unary minus cannot be applied to the base of **; use
    ///   parentheses, as in -(x ** 2) or (-x) ** 2` (`2 ** -x ** 2`); when the `primary` is a
    ///   negative literal token, the negative-literal-base error is reported at the literal's
    ///   `-` instead. So the returned operand is never followed by `**`, and it ends the chain.
    /// - A missing operand (`return 2 ** -` at the end of a line) is `invalid expression` at the
    ///   token where the operand is expected; `!` there (`2 ** -!b`) is `invalid expression` at
    ///   the `!`.
    ///
    /// Pre: peek() is Minus, directly after a `**` token.
    /// @return The negated exponent with its tree height.
    /// @throws SyntaxError as above and as parsePrimary; InternalError; std::bad_alloc.
    [[nodiscard]] ParsedExpression parseNegatedExponent() {
        if (peek().kind != TokenKind::Minus) {
            throw InternalError("Parser: expected unary - in exponent");
        }

        std::vector<SourceLocation> minusLocations;
        std::size_t openedLevels = 0;
        ParsedExpression operand;
        try {
            while (peek().kind == TokenKind::Minus) {
                const Token& minusToken = advance();
                enterNesting(minusToken.location);
                ++openedLevels;
                minusLocations.push_back(minusToken.location);
            }

            const Token& operandToken = peek();
            rejectMinusMinus(operandToken);
            const bool negativeLiteral =
                (operandToken.kind == TokenKind::IntegerLiteral ||
                 operandToken.kind == TokenKind::FloatLiteral) &&
                !operandToken.text.empty() && operandToken.text.front() == static_cast<char>(45);
            const SourceLocation operandLocation = operandToken.location;
            operand = parsePrimary();

            if (peek().kind == TokenKind::StarStar) {
                if (negativeLiteral) {
                    throw SyntaxError(operandLocation,
                                      "negative literal cannot be the base of **; "
                                      "use parentheses, as in (-2) ** 2");
                }
                throw SyntaxError(minusLocations.back(),
                                  "unary minus cannot be applied to the base of **; "
                                  "use parentheses, as in -(x ** 2) or (-x) ** 2");
            }

            for (std::size_t index = minusLocations.size(); index > 0; --index) {
                const SourceLocation operatorLocation = minusLocations[index - 1];
                const std::size_t expressionHeight = operand.height + 1;
                checkExpressionHeight(expressionHeight, operatorLocation);
                operand = ParsedExpression{
                    std::make_unique<UnaryExpr>(operatorLocation, UnaryOperator::Negate,
                                                std::move(operand.node)),
                    expressionHeight,
                };
            }
        } catch (...) {
            for (std::size_t index = 0; index < openedLevels; ++index) {
                leaveNesting();
            }
            throw;
        }

        for (std::size_t index = 0; index < openedLevels; ++index) {
            leaveNesting();
        }
        return operand;
    }

    /// Rejects a reserved `MinusMinus` token (two adjacent `-` characters).
    ///
    /// `--` is reserved for a future decrement operator and is not part of any grammar rule.
    /// Wherever the parser would otherwise report @p token as unexpected, in operand position
    /// (`return --x`), after a complete operand (`return 5--1`, `return x--`), or at the start
    /// or in the middle of a statement (`--x` alone on a line, `pass --1`), a MinusMinus token is
    /// a syntax error at the token (the first of the two `-`) with the message `-- is not an
    /// operator; put a space between the two - signs`.
    ///
    /// expect calls this on every mismatch, so every "expected ..." route (a call, pseudo-call,
    /// or numeric pseudo-call argument list closed by `--`, a statement or declaration end, a
    /// function header) reports this error; the other routes that report the current token
    /// (types, statement and module-item starts, the token after a statement-start name) call
    /// it before throwing.
    ///
    /// @param token The token the parser is about to report.
    /// @throws SyntaxError as above when @p token is a MinusMinus token; nothing otherwise.
    void rejectMinusMinus(const Token& token) const {
        if (token.kind == TokenKind::MinusMinus) {
            throw SyntaxError(token.location,
                              "-- is not an operator; put a space between the two - signs");
        }
    }
    /// Parses `primary := INTEGER | STRING | 'null' | 'true' | 'false' | IDENT | callExpr |
    /// pseudoCall` (§4.4): the plan 0002 alternatives that parseExpression parses today, plus
    /// `true` and `false` as BooleanLiteral nodes located at the keyword.
    ///
    /// Rules to implement: any other token is a syntax error at that token. parsePseudoCall's
    /// `echo` literal rule extends to BooleanLiteral: `echo(true)` and `echo(false)` are syntax
    /// errors at the argument's first byte; `typeof(true)` is accepted (§4.11.5, C10).
    ///
    /// Plan 0004 task 3 (section 4.4, P1-T3): `primary` also has the alternative `FLOAT`. A
    /// FloatLiteral token becomes a FloatLiteral node holding Token::floatValue, located at the
    /// token (the `-` of a negative literal).
    ///
    /// Plan 0004 task 6 (section 4.7.1, P1-T3): `pseudoCall` also covers the numeric
    /// pseudo-functions with a grammar rule (`round`, `round_banker`), parsed by
    /// parseNumericCall.
    ///
    /// Plan 0004 task 11 (sections 4.8.1, 4.8.8; DQ-8): `primary` also has the alternative
    /// `group`. A LeftParen here is never a call's: a call's `(` is consumed by the Identifier
    /// case through parseCallExpression and a pseudo-call's by parsePseudoCall or
    /// parseNumericCall, so the LeftParen case is parseGroup.
    ///
    /// Throws SyntaxError as above and as the called parse functions; InternalError;
    /// std::bad_alloc.
    [[nodiscard]] ParsedExpression parsePrimary() {
        rejectMinusMinus(peek());
        switch (peek().kind) {
        case TokenKind::IntegerLiteral: {
            const Token& token = advance();
            return ParsedExpression{
                std::make_unique<IntegerLiteral>(token.location, token.integerValue),
                0,
            };
        }
        case TokenKind::FloatLiteral: {
            const Token& token = advance();
            return ParsedExpression{
                std::make_unique<FloatLiteral>(token.location, token.floatValue),
                0,
            };
        }
        case TokenKind::StringLiteral: {
            const Token& token = advance();
            return ParsedExpression{
                std::make_unique<StringLiteral>(token.location, token.stringValue),
                0,
            };
        }
        case TokenKind::KeywordNull: {
            const Token& token = advance();
            return ParsedExpression{std::make_unique<NullLiteral>(token.location), 0};
        }
        case TokenKind::KeywordTrue: {
            const Token& token = advance();
            return ParsedExpression{
                std::make_unique<BooleanLiteral>(token.location, true),
                0,
            };
        }
        case TokenKind::KeywordFalse: {
            const Token& token = advance();
            return ParsedExpression{
                std::make_unique<BooleanLiteral>(token.location, false),
                0,
            };
        }
        case TokenKind::Identifier: {
            if (peek(1).kind == TokenKind::LeftParen) {
                return parseCallExpression();
            }
            const Token& token = advance();
            return ParsedExpression{std::make_unique<Identifier>(token.location, token.text), 0};
        }
        case TokenKind::KeywordEcho:
        case TokenKind::KeywordTypeof:
            return parsePseudoCall();
        case TokenKind::KeywordRound:
        case TokenKind::KeywordRoundBanker:
        case TokenKind::KeywordRoundFloat:
        case TokenKind::KeywordRoundFloatBanker:
        case TokenKind::KeywordFloor:
        case TokenKind::KeywordCeil:
        case TokenKind::KeywordIntdiv:
            return parseNumericCall();
        case TokenKind::LeftParen:
            return parseGroup();
        default:
            throw SyntaxError(peek().location, "invalid expression");
        }
    }

    // ---------------------------------------------------------------------------------------------
    // Plan 0004 task 11 (sections 4.8.7, 4.8.8, 5.2, 6.1; P2-T3 parts; CH14, CH15; DQ-8, DQ-15,
    // DQ-16): grouping parentheses and the expression tree-height rule. Groups make no AST node
    // and no new enumerator, so the validator, the evaluator, and every other AST walk are
    // unchanged. The top-down nesting count (enterNesting) stays as it is and still bounds the
    // parser's recursion; the height rule is a second, bottom-up check with the same limit.
    // ---------------------------------------------------------------------------------------------

    /// Enforces the tree-height rule (plan 0004 section 4.8.7, section 5.2 last row) for a node
    /// or group of height @p height that is about to be created or closed.
    ///
    /// Rule to implement: if the block level of the statement that holds the expression
    /// (function body 1, module-level initializer 0; plan 0003 section 6.1) plus @p height
    /// exceeds `maxNesting_` (256), throw `SyntaxError(location, "nesting exceeds parser
    /// limit")`. @p location is the node's operator token, its `!`, its call or pseudo-call
    /// `(`, or the group's `(`. For a left-associative chain whose left operand is already too
    /// tall, the caller checks at the operator before parsing its right operand. The block
    /// level is the value of `nesting_` when the statement's or initializer's top-level
    /// expression starts (before any expression level is opened); the generator records it.
    ///
    /// @param height The height of the node or group being created or closed.
    /// @param location Where a violation is reported.
    /// @throws SyntaxError as above. Never throws for an accepted height.
    ///
    void checkExpressionHeight(std::size_t height, SourceLocation location) const {
        if (blockLevel_ + height > maxNesting_) {
            throw SyntaxError(location, "nesting exceeds parser limit");
        }
    }

    /// Parses `group := '(' expression ')'` (plan 0004 sections 4.8.1, 4.8.8; DQ-8, DQ-15) and
    /// returns the inner expression's node: no AST node is made for the group, so diagnostics
    /// about the grouped expression point at the inner expression.
    ///
    /// Rules to implement:
    /// - The `(` enters one parser nesting level through enterNesting at the `(` (level 257 is
    ///   `nesting exceeds parser limit` at that `(`, before any recursion), and the level is
    ///   released at the `)` and on every error path.
    /// - Empty `()` is `invalid expression` at the `)` (the existing missing-operand route:
    ///   parseExpression reaching parsePrimary's default case at the `)` gives exactly this).
    /// - After the inner expression, any token other than `)` (a newline, end of file, `,`, or
    ///   another token) is `expected ) after expression` at that token (DQ-18).
    /// - The group's height is 1 plus the inner expression's height; closing a group whose
    ///   height breaks the tree-height rule is `nesting exceeds parser limit` at the group's
    ///   `(`, detected when its `)` is reached (checkExpressionHeight).
    /// - Anything after the `)` belongs to the enclosing rule: `(f)(1)` and `(1)(2)` fail at
    ///   the second `(` with the enclosing rule's existing message, and an unmatched `)` fails
    ///   there too. A group is never a callee and is never a statement (parseStatement keeps
    ///   `invalid statement` at a statement-start `(`).
    /// - No C++ frame per group beyond the existing parseExpression recursion, which the
    ///   top-down count bounds at 256 nested calls; a line of 100,000 `(` fails at the `(` that
    ///   would open level 257 with no stack overflow.
    ///
    /// Pre: peek() is LeftParen in operand position.
    /// Throws SyntaxError as above and as parseExpression; InternalError; std::bad_alloc.
    ///
    [[nodiscard]] ParsedExpression parseGroup() {
        const Token& leftParen = advance();
        enterNesting(leftParen.location);
        ParsedExpression grouped;
        try {
            grouped = peek().kind == TokenKind::KeywordIf ? parseConditional() : parseEquality();
            rejectMinusMinus(peek());
            if (peek().kind != TokenKind::RightParen) {
                throw SyntaxError(peek().location, "expected ) after expression");
            }
            [[maybe_unused]] const Token& rightParen = advance();
        } catch (...) {
            leaveNesting();
            throw;
        }

        leaveNesting();
        const std::size_t groupHeight = grouped.height + 1;
        checkExpressionHeight(groupHeight, leftParen.location);
        return ParsedExpression{std::move(grouped.node), groupHeight};
    }

    std::span<const Token> tokens_;
    std::size_t position_{0};
    std::size_t maxNesting_;
    std::size_t nesting_{0};
    std::size_t blockLevel_{0};
};

Parser::Parser(std::span<const Token> tokens, std::size_t maxNesting) noexcept
    : tokens_(tokens), maxNesting_(maxNesting) {}

Program Parser::parseProgram() {
    if (consumed_) {
        throw InternalError("Parser::parseProgram called more than once");
    }
    consumed_ = true;
    ParserImpl impl(tokens_, maxNesting_);
    return impl.parseProgram();
}

} // namespace philios
