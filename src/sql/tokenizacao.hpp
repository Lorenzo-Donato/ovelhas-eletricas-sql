#pragma once

#include <string>
#include <string_view>
#include <vector>

std::vector<std::string> palavras(std::string_view sql);
bool temTermo(const std::vector<std::string>& tokens, std::string_view termo);
