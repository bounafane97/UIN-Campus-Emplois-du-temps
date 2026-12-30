execute_process(
    COMMAND "${PROGRAMME}"
    WORKING_DIRECTORY "${DOSSIER}"
    INPUT_FILE "${SOURCE}/tests/parcours_menu.txt"
    OUTPUT_VARIABLE sortie
    ERROR_VARIABLE erreur
    RESULT_VARIABLE resultat
    TIMEOUT 10
)
if(NOT resultat STREQUAL "0" OR sortie MATCHES "Erreur :")
    message(FATAL_ERROR "Parcours du menu échoué : ${resultat}\n${sortie}\n${erreur}")
endif()
string(REGEX MATCHALL "Jour 1 09:00-10:00" affichages "${sortie}")
list(LENGTH affichages nombre)
if(NOT nombre EQUAL 3)
    message(FATAL_ERROR "Les trois vues doivent afficher la séance.\n${sortie}")
endif()
foreach(nom IN ITEMS test_menu_couverture.csv export_menu_couverture.csv)
    if(NOT EXISTS "${DOSSIER}/${nom}")
        message(FATAL_ERROR "Fichier attendu absent : ${nom}")
    endif()
    file(REMOVE "${DOSSIER}/${nom}")
endforeach()
