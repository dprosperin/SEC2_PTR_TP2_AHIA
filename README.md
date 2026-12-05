# Code source pour les TP de temps réel SEC2

## Partie 1
### Travail à réaliser

#### Question 1

Les structures qui représentent les tâches sont en lignes 16.
```c
RT_TASK task1;
RT_TASK task2;
RT_TASK task3;
```

Il y a aussi un mutex et un semaphore en ligne 19 et 20 :
```c
RT_MUTEX mutex_cmpt;
RT_SEM barrier;
```

#### Question 2

Les tâches sont crées puis lancées de la manière suivante dans le main :
```c
int err;
  if (err = rt_task_create(&task1, "th1", 0, 10, 0)) {
      cerr << "Error task create: " << strerror(-err) << endl << flush;
      exit(EXIT_FAILURE);
  }
```

Au début, chaque tâche affiche leurs nom grâce à la fonction `void starting(string st_before, string st_after)` qui fait un ` cout << st_before << ">> start " <<  info.name << flush;` au démarrage en début de tâche.

La tâche 3 n'affiche son nom au démarrage car elle n'est tout simplement pas démarré dans le main.


En ajoutant ces lignes en ligne 76 dans le main; on démarre la tâche.
```c
if (err = rt_task_start(&task3, &print_cmpt, 0)) {
      cerr << "Error task start: " << strerror(-err) << endl << flush;
      exit(EXIT_FAILURE);
  }
```

De plus, on voit dans la console que cette tâche est bien démarré : `>> start th3`

### Question 3
À l'aide cette ligne : `rt_sem_broadcast(&barrier);` on relache toute les taches en attente.

### Question 4
En mettant la priorité de la tache 3 à 11 elle divient plus prioritaire et elle peut donc ce lancer

### Question 5
Le mecanisme pour avoir une tâche périodique :

```c
rt_task_set_periodic(NULL, 0, 100000000);

while(1) {
    rt_task_wait_period(NULL);
    ...
}
```

La période de la tâche2 est de 100000000 ce qui correspond au nombre de click de la clock.

La période de la tache3 est de 1000000000.

La note dit par défaut que la clock est d'une 1 nanoseconde.

Donc la tâche2 une est de 0.1 sec et la tâche3 est de 1 secondes.


Pour que l'affichage se fasse tous les 250 ms: 

```c
rt_task_set_periodic(NULL, 0, 250000000);
```

### Question 6
Il devrait afficher -1 ou 0 et on commence à -1 car au démarrage test vaut 0. 

La plage des valeurs observée entre 1 et 5. 

Or cmpt est incrémenté et décrémenté par la tâche1 et tâche2. Les actions de lecture, ecriture puis lecture ne sont pas atomique donc les sont interrompu pendant la manipulation de la variable cmpt. 

Pour proteger les actions appliquées sur cmpt il faut l'encadrer dans un mutex.

## Mécanisme de synchronisation avec Xenoami
### Question 1

Les existe plusieurs méchanisme de synchronisation avec Xenoami tel que :
 - Les Task management services qui traite du multithreading premptif
 - Les Mutex services utilisant des mutex
 - Les Semaphore Services
 - Les Event flag group services utilisant des flags discret pour les notifications inter-tâche 
 - Les Condition variable services qui suspend l'execution d'une tâche à moins qu'une condition soit satisfait sur une données partagées

 Le mecanisme de synchronisation classique utilise la fonction `rt_task_join` pour attendre tant qu'une autre tâche se termine pour continuer.

 ### Question 2

On aurait bien pu utiliser un Event Flag Group et envoyer l'événement sur le flag "evt!" De la task21 en levant le bit 0 et attendre dans la tâsk que ce bit soit levé pour continuer l'exécution de la tâche 22.

## Question 3 – Mise en place d'un event flag group

### Principe

Un *event flag group* Xenomai (API Alchemy) est un mot de bits partagé entre les tâches. Chaque bit représente un événement : une tâche **signale** un événement en mettant un bit à 1, une autre tâche **attend** qu'un ou plusieurs bits passent à 1. Ici, on s'en sert pour synchroniser deux tâches :

- `task21` (fonction `server`) : serveur TCP sur le port 8888, qui reçoit les messages du client ;
- `task22` (fonction `print_cat`) : affiche un chat chaque fois que le client envoie le caractère `'1'`.

### 1. Déclaration

Le descripteur de l'event et le masque associé à l'événement sont déclarés en global :

    #define EVT_DATA_RECEIVED (1 << 0)   // bit 0 : message '1' reçu
    static RT_EVENT evt;

Le mot-clé `static` limite la visibilité de ces symboles au fichier.

### 2. Création

L'event est créé dans `main()` avec un masque initial nul et un réveil des tâches en attente par ordre de priorité (`EV_PRIO`) :

    if (err = rt_event_create(&evt, "evt", 0, EV_PRIO))
    {
        cerr << "Error event create: " << strerror(-err) << endl;
        exit(EXIT_FAILURE);
    }

**Point important :** l'event doit être créé **avant** le démarrage des tâches (`rt_task_start`). Lors d'un premier essai, il était créé après : `print_cat` appelait `rt_event_wait` sur un descripteur pas encore initialisé, et la fonction renvoyait `-22` (`-EINVAL`, argument invalide).

### 3. Signalement (tâche `server`)

Quand le serveur reçoit un message qui commence par `'1'`, il met le bit `EVT_DATA_RECEIVED` à 1 :

    if (client_message[0] == '1') {
        rt_event_signal(&evt, EVT_DATA_RECEIVED);
        cout << "Received 1" << endl;
    }

Les tâches dont la condition d'attente est remplie sont réveillées immédiatement.

### 4. Attente et consommation (tâche `print_cat`)

    int ret = rt_event_wait(&evt, EVT_DATA_RECEIVED,
                            &got, EV_ANY, TM_INFINITE);
    if (ret < 0)
        break;

    rt_event_clear(&evt, got, NULL);

    if (got & EVT_DATA_RECEIVED)
        /* affichage du chat */

- `EV_ANY` : la tâche se réveille dès qu'au moins un bit du masque est à 1 (`EV_ALL` exigerait que tous les bits soient à 1, ce qui revient au même ici avec un seul bit) ;
- `TM_INFINITE` : la tâche reste bloquée sans limite de temps tant que l'événement n'arrive pas ;
- `got` reçoit la valeur du masque au moment du réveil, ce qui permet de savoir quel événement s'est produit ;
- `rt_event_clear` remet les bits reçus à 0. L'attente ne consomme pas les bits : sans cet appel, le bit resterait à 1 et la boucle afficherait le chat en continu.

### Résultat

Chaque envoi de `'1'` par le client réveille `print_cat`, qui affiche le chat une fois. Les autres messages sont seulement acquittés par le serveur (`ack`).

### Limites

Les deux tâches font des appels système Linux (`cout`, `recv`, `write`), ce qui les fait passer en mode secondaire : elles perdent leurs garanties temps réel pendant ces appels. C'est acceptable pour ce TP. Dans une application temps réel réelle, on utiliserait `rt_printf()` et on confierait la partie réseau à un thread Linux classique.

# 6 - Caractérisation de l'application

## Question 1
```
$ ./perf 60fps3.mp4
frame: 387
esc to exit
mean:1.77597, min:0.148579, max: 7.58758 (samples:387)
mean:5.49523, min:3.64279, max: 8.9265 (samples:386)
mean:0.00581814, min:0.002173, max: 0.03506 (samples:259)
mean:1.91787, min:1.23181, max: 4.13741 (samples:386)
mean:1.57477, min:1.03202, max: 2.84832 (samples:386)
```

```
$ ./perf 60fps5.mp4
frame: 900
esc to exit
mean:1.88564, min:0.150302, max: 8.24603 (samples:900)
mean:4.41333, min:3.04708, max: 10.3237 (samples:899)
mean:0.00544044, min:0.002344, max: 0.035903 (samples:423)
mean:2.04856, min:1.36196, max: 3.70886 (samples:871)
mean:1.38782, min:0.905045, max: 3.5797 (samples:871)
```

```
$ ./perf 60fps6.mp4
frame: 1301
esc to exit
mean:1.8197, min:0.094877, max: 8.47659 (samples:1301)
mean:4.56906, min:3.27564, max: 8.8824 (samples:1300)
mean:0.0056339, min:0.002562, max: 0.018938 (samples:61)
mean:2.04569, min:1.32426, max: 3.89547 (samples:1294)
mean:1.39037, min:0.911006, max: 3.50721 (samples:1294)
```

Ces mesures correspondent au mesures temporelles (moyenne, minimun et maximun) lors des opérations de calules suivantes :
- capture          : Extraction de la frame courante vers la matrice inputImg
- markers          : Détection des markers sur l'image courante
- ComputeTransform : Calcule de la transformé de la matrice
- ApplyTransform   : Application de la transformation à l'image d'entrée
- FindCenter       : Terminaison du centre du disque

Chaque valeurs numérique correpond à une différence temporelle exprimée en milliseconde. La précision est de l'ordre de la nanoseconde. C'est la fonction `computeDiff` qui réalise cette opération :
```c
double computeDiff(struct timespec *start, struct timespec *stop){
  double accum;
    accum = (double)( stop->tv_sec - start->tv_sec )
          + (double)( stop->tv_nsec - start->tv_nsec )
            / BILLION;
    accum *= MS;
    return accum;
}
```

## Question 2

Le fréquence moyenne à laquelle on peut réaliser le traitement complet d’une image est de environ : 
(1.77597 * 387 + 5.49523 * 386 + 0.00581814 * 259 + 1.91787 * 386 + 1.57477 * 386) / 387 = 10.7445093237 msec
f = 1 / T ≈ 1 / 10,74 ms ≈ 93 images/s.

Le pire fréquence à laquelle on peut réaliser le traitement complet d’une image est de environ : 
(7.58758  * 387 + 8.9265 * 386 + 0.03506 * 259 + 4.13741 * 386 + 2.84832 * 386) / 387 = 23.4821570543 msec
f = 1 / T ≈ 1 / 23.48 ms ≈ 42.5 images/s.

Dans le pire cas, la fréquence à laquelle on peut réaliser le traitement complet d’une image est de environ de 42.5 images/s ce qui est suppérieur à 60 images/s donc mon pc est assez puissant.
