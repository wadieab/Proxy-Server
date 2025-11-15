#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "threadpool.h"
#include <unistd.h>


threadpool* create_threadpool(int num_threads_in_pool) {
    if (num_threads_in_pool < MAXT_IN_POOL && num_threads_in_pool < 1) {
        return NULL;
    }
    threadpool * thtrds = (threadpool *) malloc(sizeof(threadpool));
    if (thtrds == NULL) {
        perror("error: <sys_call>\n");
        exit(1);
    }
    thtrds->num_threads = num_threads_in_pool;
    thtrds->qsize = 0;
    thtrds->threads = (pthread_t *) malloc(sizeof(pthread_t)*num_threads_in_pool);
    if (thtrds->threads == NULL) {
        free(thtrds);
        perror("error: <sys_call>\n");
        exit(1);
    }
    thtrds->qhead = NULL;
    thtrds->qtail = NULL;
    if(pthread_mutex_init(&thtrds->qlock, NULL)) {
        perror("error: <sys_call>\n");
        exit(1);
    }
    if(pthread_cond_init(&thtrds->q_not_empty , NULL)) {
        perror("error: <sys_call>\n");
        exit(1);
    }
    if(pthread_cond_init(&thtrds->q_empty , NULL)) {
        perror("error: <sys_call>\n");
        exit(1);
    }
    thtrds->shutdown = 0;
    thtrds->dont_accept = 0;
    for (int i = 0 ; i < num_threads_in_pool ; i++) {
        if(pthread_create(&thtrds->threads[i], NULL , do_work , (void *)thtrds)) {
            perror("error: <sys_call>\n");
            exit(1);
        }
    }
    return thtrds;
}

void* do_work(void* p) {
    threadpool * tharg = (threadpool*) p;
    work_t * thwrk = NULL;
    
    while (1) {
        pthread_mutex_lock(&(tharg->qlock));
        
        if (tharg->qsize == 0) {
            if (tharg->shutdown == 1) {
                pthread_mutex_unlock(&(tharg->qlock));
                pthread_exit(NULL);
            }
                    
            if (tharg->qhead == NULL) {
                pthread_cond_wait(&tharg->q_not_empty , &tharg->qlock);
            }
            
            if (tharg->shutdown == 1) {
                pthread_mutex_unlock(&(tharg->qlock));
                pthread_exit(NULL);
            }
        }
        
        
            thwrk = tharg->qhead;
        
            

            if(tharg->qsize == 0) {
                tharg->qhead = NULL;
                tharg->qtail = NULL;
            }
            else {
                tharg->qhead = thwrk->next;
            }
                
        tharg->qsize--;

                if(tharg->qsize == 0 && tharg->dont_accept) {
                    //the q is empty again, now signal that its empty.
                    pthread_cond_signal(&(tharg->q_empty));
                }
        
        pthread_mutex_unlock(&(tharg->qlock));
                (thwrk->routine) (thwrk->arg);   //actually do work.
                free(thwrk);
        
        }
    
    return NULL;
}

void dispatch(threadpool* from_me, dispatch_fn dispatch_to_here, void *arg) {
    
    if (from_me->dont_accept == 1) {
        return;
    }
    
    pthread_mutex_lock(&(from_me->qlock));
    work_t * thwrk = (work_t *) malloc(sizeof(work_t));
    
    if (thwrk == NULL) {
        perror("error: <sys_call>\n");
        exit(1);
    }
    
    
    
    thwrk->arg = arg;
    thwrk->routine = dispatch_to_here;
    thwrk->next = NULL;
    
    
    
    if (from_me->qsize == 0) {
        from_me->qhead = thwrk;
        from_me->qtail = thwrk;
        from_me->qsize++;
        pthread_cond_signal(&(from_me->q_not_empty));
    }
    else {
        from_me->qtail->next = thwrk;
        from_me->qtail = from_me->qtail->next;
        from_me->qsize++;
    }
    
    pthread_mutex_unlock(&(from_me->qlock));
    
}

void destroy_threadpool(threadpool* destroyme) {
    pthread_mutex_lock(&(destroyme->qlock));
    destroyme->dont_accept = 1;
    
    if (destroyme->qsize != 0) {
        pthread_cond_wait(&(destroyme->q_empty),&(destroyme->qlock));  //wait until the q is empty.
    }
    
    destroyme->shutdown = 1;  //allow shutdown
    pthread_cond_broadcast(&(destroyme->q_not_empty));  //allow code to return NULL;
    pthread_mutex_unlock(&(destroyme->qlock));
    
    for(int i = 0 ; i < destroyme->num_threads;i++) {
        pthread_join(destroyme->threads[i],NULL);
    }
    
    free(destroyme->threads);

    pthread_mutex_destroy(&(destroyme->qlock));
    pthread_cond_destroy(&(destroyme->q_empty));
    pthread_cond_destroy(&(destroyme->q_not_empty));

}
