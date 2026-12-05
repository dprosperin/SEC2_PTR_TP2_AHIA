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
Il devrait afficher 0 ou 1. 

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