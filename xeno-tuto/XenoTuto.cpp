#include <iostream>
#include <unistd.h>

#include <sys/mman.h>

#include <alchemy/task.h>
#include <alchemy/mutex.h>
#include <alchemy/sem.h>

using namespace std;

/* variables partagées */
int cmpt = 0;

/* Declaration des structures de tâches, mutex, sémaphore, etc. */
RT_TASK task1;
RT_TASK task2;
RT_TASK task3;
RT_MUTEX mutex_cmpt;
RT_SEM barrier;

void starting(string st_before, string st_after);
void finishing();

void loop_plusplus(void *arg);
void loop_ctrl(void *arg);
void print_cmpt(void *arg);

int main(int argc, char **argv) {    
  // Réservation de la mémoire pour éviter le swap mémoire
  mlockall(MCL_CURRENT | MCL_FUTURE);

  cout<<"#################################"<<endl;
  cout<<"#          XENO TUTO 1          #"<<endl;
  cout<<"#################################"<<endl;

  /* -------- Creation des taches --------
    rt_task_create : https://doc.xenomai.org/v3/html/xeno3prm/group__alchemy__task.html#ga03387550693c21d0223f739570ccd992
  */
  int err;
  if (err = rt_task_create(&task1, "th1", 0, 10, 0)) {
      cerr << "Error task create: " << strerror(-err) << endl << flush;
      exit(EXIT_FAILURE);
  }
  if (err = rt_task_create(&task2, "th2", 0, 12, 0)) {
      cerr << "Error task create: " << strerror(-err) << endl << flush;
      exit(EXIT_FAILURE);
  }
  if (err = rt_task_create(&task3, "th3", 0, 11, 0)) {
      cerr << "Error task create: " << strerror(-err) << endl << flush;
      exit(EXIT_FAILURE);
  }

  /** -------- Creation des mutex -------- 
    rt_mutex_create :	https://doc.xenomai.org/v3/html/xeno3prm/group__alchemy__mutex.html#gac89c13a781e4636acf9e66f02d9feb83
  */
  rt_mutex_create(&mutex_cmpt, "m_cmpt");

  /** -------- creation semaphore -------- 
    rt_sem_create	: https://doc.xenomai.org/v3/html/xeno3prm/group__alchemy__sem.html#gaba36e3ac8972ea74feb60640e58d1ceb
  */
   rt_sem_create(&barrier, "s_sync", 0, S_FIFO);

  /** -------- Demarrage des tâches -------- 
    rt_task_start	: https://doc.xenomai.org/v3/html/xeno3prm/group__alchemy__task.html#ga3ee3863a29497e2181d49d5b3ecfd855
  */
  /* Demarrage des taches */
  if (err = rt_task_start(&task1, &loop_plusplus, 0)) {
      cerr << "Error task start: " << strerror(-err) << endl << flush;
      exit(EXIT_FAILURE);
  }
  if (err = rt_task_start(&task2, &loop_ctrl, 0)) {
      cerr << "Error task start: " << strerror(-err) << endl << flush;
      exit(EXIT_FAILURE);
  }
  if (err = rt_task_start(&task3, &print_cmpt, 0)) {
      cerr << "Error task start: " << strerror(-err) << endl << flush;
      exit(EXIT_FAILURE);
  }
  
  rt_sem_v(&barrier);
  rt_sem_v(&barrier);
  rt_sem_v(&barrier);
  pause();

  return 0;
}

void loop_plusplus(void *arg)
{
  string st_before = "\n      ____ \n     /___/\\_             ";
  string st_after = "\n  \\   __    __ \\ \\       \n __\\  \\_\\   \\_\\ \\ \\   __ ";
  
  
  starting(st_before, st_after);

  for(int i = 0; i < 10000000000; i++){

    rt_mutex_acquire(&mutex_cmpt, TM_INFINITE);
      cmpt ++;
      cmpt --;
    rt_mutex_release(&mutex_cmpt);
  }
  finishing();
  exit(1);
}

void loop_ctrl(void *arg){
  string st_before = "\n    _\\   \\/_/\\__          \n  __\\       \\/_/\\        ";
  string st_after = "\n/_/\\    __   __  \\ \\_/_/\\ \n\\_\\/_\\__\\/\\__\\/\\__\\/_\\_\\/ \n   \\_\\/_/\\       /_\\_\\/  \n      \\_\\/       \\_\\/    ";
  
  starting(st_before, st_after);

  rt_task_set_periodic(NULL, 0, 100000000); // rt_task_set_periodic : https://xenomai.org/documentation/xenomai-3/html/xeno3prm/group__alchemy__task.html#gababee94264156693cd4f5b9b70d3c5a1
  while(1){
    rt_task_wait_period(NULL); // rt_task_wait_period : https://xenomai.org/documentation/xenomai-3/html/xeno3prm/group__alchemy__task.html#ga1645d3a072ef3cefeed3bcbb27dcf108
    static int test = 0;
    
    if (test){
      test = 0;
      rt_mutex_acquire(&mutex_cmpt, TM_INFINITE);
      cmpt ++;
      rt_mutex_release(&mutex_cmpt);
    } else {
      test = 1;
      rt_mutex_acquire(&mutex_cmpt, TM_INFINITE);
      cmpt --;
      rt_mutex_release(&mutex_cmpt);
    }
    
  }
  finishing();
}

void print_cmpt(void *arg){  
  starting("", "");

  rt_task_set_periodic(NULL, 0, 250000000);
  while(1){
    rt_task_wait_period(NULL);

    rt_mutex_acquire(&mutex_cmpt, TM_INFINITE);
    cout << cmpt << endl;
    rt_mutex_release(&mutex_cmpt);
  }
  finishing();
}

void starting(string st_before, string st_after){
  RT_TASK_INFO	info; // https://doc.xenomai.org/v3/html/xeno3prm/structRT__TASK__INFO.html
  rt_task_inquire(NULL, &info); // https://doc.xenomai.org/v3/html/xeno3prm/group__alchemy__task.html#ga53bad6acf5496f8008e594954507dce8
  cout << st_before << ">> start " <<  info.name << flush;

  rt_sem_p(&barrier, TM_INFINITE); // rt_sem_p : https://doc.xenomai.org/v3/html/xeno3prm/group__alchemy__sem.html#gadd299dfe4a53194870bf4e158ca89d1f
  cout << st_after << ">> go go go " << info.name << flush;
}

void finishing(){
  RT_TASK_INFO	info; // https://doc.xenomai.org/v3/html/xeno3prm/structRT__TASK__INFO.html
  rt_task_inquire(NULL, &info); // https://doc.xenomai.org/v3/html/xeno3prm/group__alchemy__task.html#ga53bad6acf5496f8008e594954507dce8
  cout << "<< end " <<  info.name << endl;
}