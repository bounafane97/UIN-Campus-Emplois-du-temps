// ============================================================
// include/uincampus/edt/persistance.hpp
// Déclarations des fonctions de lecture et d’écriture CSV.
// ============================================================
#pragma once

#include "uincampus/edt/planning.hpp"

#include <filesystem>

namespace uin::edt
{

/// Enregistre le planning dans un fichier CSV.
void sauvegarder(const Planning& planning, const std::filesystem::path& fichier);
/// Charge et valide un planning depuis un fichier CSV.
[[nodiscard]] Planning charger(const std::filesystem::path& fichier);
/// Exporte les séances correspondant à une vue et un identifiant.
void exporterEmploiDuTemps(const Planning& planning, VuePlanning vue, const std::string& code,
                           const std::filesystem::path& fichier);

} // namespace uin::edt
