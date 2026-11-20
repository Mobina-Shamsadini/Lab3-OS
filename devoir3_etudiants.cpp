
////////////////////////////////////////////////////////////////
//devoir3.cpp
//Créé par: Sara Séguin
//Date: 16 novembre 2026
//CE FICHIER N'EST PAS EXHAUSTIF, IL DONNE SIMPLEMENT DES EXEMPLES
//ET UNE CERTAINE STRUCTURE. À Vous de modifier.
////////////////////////////////////////////////////////////////

#include <iostream>
#include <stdlib.h>
#include <stdio.h>
#include <sstream>
#include <vector>
#include <bitset>
#include <fstream>
#include <string>

#define PAGE_t 256 //Taille d'une page (256 bytes)

////////////////////////////////////////////////////////////////
//Cette fonction retourne la valeur du byte signé
//Créé par:
//Date:
//Modifié par:
//Description:
////////////////////////////////////////////////////////////////
int fct_SignedByte(int page, int offset)
{
    // Fonction temporaire non utilisée.
    // Les octets signés sont lus directement dans la mémoire physique.
    return 0;
}

////////////////////////////////////////////////////////////////
//Cette fonction créé un masque afin de lire les bits nécessaires.
//NE PAS MODIFIER ET UTILISER TEL QUEL DANS LE MAIN
//Créé par: Sara Séguin
//Modifié par:
//Description:
////////////////////////////////////////////////////////////////
unsigned createMask(unsigned a, unsigned b)
{
    unsigned r = 0;
    for(unsigned i=a;i<=b;i++)
    {
        r |= 1 << i;
    }
    return r;
}

//////////////////////
//////////////////////////////////////////////////////////
// PROGRAMME PRINCIPAL
//////////////////////////////////////////////////////////
int main()
{
    //Initialisation et déclarations
    std::vector<signed char> memPhysique(256 * PAGE_t, 0);
    int adressePhysique[1000] = {0};
    int tablePage[256][2] = {0};

    std::vector<int> adresseLogique;
    std::vector<int> valeursSignees;

    //////////////////////////////////////////////////////////
    // ÉTAPE 1 : LECTURE DES ADRESSES LOGIQUES
    //////////////////////////////////////////////////////////

    std::ifstream fichierAdresses("addresses.txt");

    if (!fichierAdresses.is_open())
    {
        std::cerr << "Erreur : impossible d'ouvrir addresses.txt"
                  << std::endl;
        return 1;
    }

    int adresse;

    while (fichierAdresses >> adresse)
    {
        adresseLogique.push_back(adresse);
    }

    fichierAdresses.close();

    if (adresseLogique.size() != 1000)
    {
        std::cerr << "Erreur : le fichier doit contenir 1000 adresses"
                  << std::endl;
        return 1;
    }

    std::cout << "Nombre d'adresses lues : "
              << adresseLogique.size() << std::endl;

    //////////////////////////////////////////////////////////
    // ÉTAPE 2 : EXTRACTION DES PAGES ET DES OFFSETS
    //////////////////////////////////////////////////////////

    std::vector<int> bits_offset, bits_page;

    //Créer un masque pour lire les bits 0 à 7 (offset)
    unsigned r = 0;
    r = createMask(0,7);

    //Créer un masque pour lire les bits 8 à 15 (page)
    unsigned r2 = 0;
    r2 = createMask(8,15);

    //Boucler sur les 1000 adresses
    for (int i = 0; i < adresseLogique.size(); i++)
    {
        //Conserver les 16 bits les moins significatifs
        unsigned adresse16 = adresseLogique[i] & 0xFFFF;

        //Extraire le numéro de page et l'offset
        int page = (adresse16 & r2) >> 8;
        int offset = adresse16 & r;

        //Enregistrer les résultats
        bits_page.push_back(page);
        bits_offset.push_back(offset);
    }

    //Afficher les cinq premières adresses
    for (int i = 0; i < 5; i++)
    {
        std::cout << "Adresse : " << adresseLogique[i]
                  << " | Page : " << bits_page[i]
                  << " | Offset : " << bits_offset[i]
                  << std::endl;
    }

    //////////////////////////////////////////////////////////
    // ÉTAPE 3 : TABLE DE PAGES ET MÉMOIRE PHYSIQUE
    //////////////////////////////////////////////////////////

    //Ouvrir le fichier représentant le disque
    std::ifstream fichierDisque("simuleDisque.bin",
                                std::ios::binary);

    if (!fichierDisque.is_open())
    {
        std::cerr << "Erreur : impossible d'ouvrir simuleDisque.bin"
                  << std::endl;
        return 1;
    }

    //Initialiser les compteurs
    int prochainFrame = 0;
    int nombreDefautsPage = 0;

    //Traiter chaque adresse logique
    for (int i = 0; i < bits_page.size(); i++)
    {
        int page = bits_page[i];

        //Vérifier si la page est déjà chargée en mémoire
        if (tablePage[page][1] != 1)
        {
            //La page est absente : défaut de page

            //Vérifier si un frame est disponible
            if (prochainFrame >= 256)
            {
                std::cerr << "Erreur : mémoire physique pleine"
                          << std::endl;
                return 1;
            }

            //Trouver la position de la page sur le disque
            fichierDisque.seekg(page * PAGE_t,
                                std::ios::beg);

            if (!fichierDisque)
            {
                std::cerr << "Erreur : déplacement impossible"
                          << std::endl;
                return 1;
            }

            //Copier les 256 octets dans la mémoire physique
            fichierDisque.read(
                reinterpret_cast<char*>(
                    memPhysique.data() + prochainFrame * PAGE_t
                ),
                PAGE_t
            );

            if (!fichierDisque)
            {
                std::cerr << "Erreur : lecture de la page impossible"
                          << std::endl;
                return 1;
            }

            //Mettre à jour la table de pages
            tablePage[page][0] = prochainFrame;
            tablePage[page][1] = 1;

            //Passer au prochain frame disponible
            prochainFrame++;

            //Incrémenter le nombre de défauts de page
            nombreDefautsPage++;
        }

        //Récupérer le frame associé à la page
        int frame = tablePage[page][0];

        //Calculer l'adresse physique
        adressePhysique[i] = frame * PAGE_t + bits_offset[i];

        //Lire le byte signé depuis la mémoire physique
        valeursSignees.push_back(
            static_cast<int>(memPhysique[adressePhysique[i]])
        );
    }

    fichierDisque.close();

    //////////////////////////////////////////////////////////
    // AFFICHAGE DES RÉSULTATS
    //////////////////////////////////////////////////////////

    //Afficher les cinq premières traductions
    for (int i = 0; i < 5; i++)
    {
        std::cout << "Virtuelle : " << adresseLogique[i]
                  << " | Physique : " << adressePhysique[i]
                  << " | Valeur dec : " << valeursSignees[i]
                  << std::endl;
    }

    //Afficher le nombre total de défauts de page
    std::cout << "Nombre de défauts de page : "
              << nombreDefautsPage << std::endl;

    //////////////////////////////////////////////////////////
    // ÉTAPE 4 : CRÉATION DU FICHIER DE SORTIE
    //////////////////////////////////////////////////////////

    //Ouvrir le fichier de sortie
    std::ofstream fichierSortie("resultats.txt");

    if (!fichierSortie.is_open())
    {
        std::cerr << "Erreur : impossible de créer resultats.txt"
                  << std::endl;
        return 1;
    }

    //Écrire les résultats des 1000 adresses
    for (int i = 0; i < adresseLogique.size(); i++)
    {
        //Convertir le byte signé en représentation binaire
        unsigned char valeurOctet =
            static_cast<unsigned char>(valeursSignees[i]);

        std::bitset<8> valeurBinaire(valeurOctet);

        //Écrire une ligne dans le fichier
        fichierSortie << "Virtuelle : " << adresseLogique[i]
                      << " Physique : " << adressePhysique[i]
                      << " Valeur dec : " << valeursSignees[i]
                      << " Valeur bin : " << valeurBinaire
                      << std::endl;
    }

    //Fermer le fichier de sortie
    fichierSortie.close();

    std::cout << "Fichier resultats.txt créé avec succès."
              << std::endl;

    //Calculer le taux de défauts de page
    double tauxDefautsPage =
        (static_cast<double>(nombreDefautsPage) /
         adresseLogique.size()) * 100.0;

    std::cout << "Taux de défauts de page : "
              << tauxDefautsPage << " %" << std::endl;

    //////////////////////////////////////////////////////////
    // À COMPLÉTER : TLB ET ALGORITHME LRU
    //////////////////////////////////////////////////////////

    return 0;
}
