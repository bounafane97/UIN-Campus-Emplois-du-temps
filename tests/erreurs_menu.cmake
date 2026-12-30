execute_process(COMMAND "${PROGRAMME}" INPUT_FILE "${SOURCE}/tests/erreurs_menu.txt"
    OUTPUT_VARIABLE sortie RESULT_VARIABLE resultat TIMEOUT 10)
if(NOT resultat STREQUAL "0")
    message(FATAL_ERROR "Fin inattendue du menu : ${resultat}\n${sortie}")
endif()
foreach(message IN ITEMS "avant de planifier" "Aucun identifiant disponible" "Lecture impossible"
        "Ressource inconnue" "Capacite de la salle insuffisante" "Heure invalide" "Conflit de salle"
        "Identifiant deja utilise")
    string(FIND "${sortie}" "${message}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "Message absent : ${message}\n${sortie}")
    endif()
endforeach()
execute_process(COMMAND "${PROGRAMME}" --inconnue RESULT_VARIABLE code OUTPUT_QUIET ERROR_QUIET)
if(NOT code STREQUAL "1")
    message(FATAL_ERROR "Une option inconnue doit être refusée.")
endif()
