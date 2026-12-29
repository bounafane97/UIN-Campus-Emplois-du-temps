#pragma once

#include "uincampus/edt/planning.hpp"

#include <filesystem>

namespace uin::edt
{

void sauvegarder(const Planning& planning, const std::filesystem::path& fichier);
[[nodiscard]] Planning charger(const std::filesystem::path& fichier);
void exporterEmploiDuTemps(const Planning& planning, VuePlanning vue, const std::string& code,
                           const std::filesystem::path& fichier);

} // namespace uin::edt
