#pragma once

// Internal to the Learning Zone: one function per module, each in its own file, and short builders for the
// lesson text.

#include "quantcore/learn.hpp"

#include <string>

namespace qp {

LearnModule learnModuleStart();
LearnModule learnModuleMental();
LearnModule learnModuleCounting();
LearnModule learnModuleProb();
LearnModule learnModuleEv();
LearnModule learnModuleStats();
LearnModule learnModuleProcess();
LearnModule learnModuleBetting();
LearnModule learnModuleMarkets();
LearnModule learnModuleOptions();
LearnModule learnModulePoker();
LearnModule learnModulePuzzles();

namespace learnkit {

inline LearnText heading(std::string text) { return {LearnBlock::Heading, std::move(text)}; }
inline LearnText para(std::string text) { return {LearnBlock::Para, std::move(text)}; }
// One bullet per line.
inline LearnText bullets(std::string text) { return {LearnBlock::Bullets, std::move(text)}; }
inline LearnText formula(std::string text) { return {LearnBlock::Formula, std::move(text)}; }
inline LearnText tip(std::string text) { return {LearnBlock::Tip, std::move(text)}; }

}  // namespace learnkit
}  // namespace qp
