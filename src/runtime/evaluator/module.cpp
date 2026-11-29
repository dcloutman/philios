#include "runtime/evaluator/module.hpp"

#include "analysis/semantic_analyzer/validator.hpp"
#include "common/errors.hpp"
#include "frontend/lexer/lexer.hpp"
#include "frontend/lexer/token.hpp"
#include "frontend/parser/parser.hpp"
#include "runtime/environment/environment.hpp"
#include "runtime/evaluator/completion.hpp"
#include "runtime/evaluator/execution_context.hpp"
#include "runtime/object_model/function.hpp"

#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace philios {

std::unique_ptr<Module> Module::load(ExecutionContext& context, std::string source) {
    std::unique_ptr<Module> module = std::make_unique<Module>(Passkey{}, std::move(source));

    Lexer lexer(module->source_);
    const std::vector<Token> tokens = lexer.tokenize();

    Parser parser(tokens, context.kMaxParseNesting);
    module->program_ = parser.parseProgram();
    validateProgram(module->program_);

    module->environment_ = std::make_shared<Environment>(nullptr);
    for (const ModuleItem& item : module->program_) {
        if (!item) {
            throw InternalError("Module::load: null module item");
        }

        switch (item->kind()) {
        case NodeKind::FunctionDecl: {
            const std::shared_ptr<const FunctionDecl> declaration = asFunctionDecl(item);
            if (!declaration) {
                throw InternalError("Module::load: module item kind mismatch");
            }
            module->environment_->define(
                declaration->name(),
                std::make_shared<Function>(declaration, module->environment_));
            break;
        }
        case NodeKind::ConstDecl:
        case NodeKind::SymbolDecl:
            break;
        default:
            throw InternalError("Module::load: invalid module item kind");
        }
    }

    for (const ModuleItem& item : module->program_) {
        if (!item) {
            throw InternalError("Module::load: null module item");
        }

        switch (item->kind()) {
        case NodeKind::FunctionDecl:
            break;
        case NodeKind::ConstDecl:
        case NodeKind::SymbolDecl: {
            const Completion completion = item->evaluate(context, module->environment_);
            if (completion.kind != CompletionKind::Normal) {
                throw InternalError("Module::load: module initializer completion must be Normal");
            }
            if (completion.value == nullptr) {
                throw InternalError("Module::load: null module initializer completion value");
            }
            break;
        }
        default:
            throw InternalError("Module::load: invalid module item kind");
        }
    }

    return module;
}

Module::Module([[maybe_unused]] Passkey passkey, std::string source) noexcept
    : source_(std::move(source)) {}

Module::~Module() {
    release();
}

void Module::release() noexcept {
    if (environment_ != nullptr) {
        environment_->releaseBindings();
        environment_.reset();
    }

    program_.clear();
    source_.clear();
}

const std::shared_ptr<Environment>& Module::environment() const noexcept {
    return environment_;
}

} // namespace philios
