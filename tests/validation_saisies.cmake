# Vérifie les messages de correction du menu avec une entrée simulée.
execute_process(
    COMMAND "${PROGRAMME}"
    INPUT_FILE "${SOURCE}/tests/saisies_invalides.txt"
    OUTPUT_VARIABLE sortie
    ERROR_VARIABLE erreur
    RESULT_VARIABLE resultat
    TIMEOUT 10
)
if(NOT resultat STREQUAL "0")
    message(FATAL_ERROR "Le menu a échoué : ${resultat} ${erreur}")
endif()
foreach(message IN ITEMS "champ est obligatoire" "Saisis un entier" "Identifiant deja utilise"
        "Identifiant inconnu" "La fin doit etre apres le debut")
    string(FIND "${sortie}" "${message}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "Message attendu absent : ${message}\n${sortie}")
    endif()
endforeach()
