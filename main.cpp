#include <cstdio>
#include <cstdlib>
#include <unistd.h>
#include <sys/shm.h>//为第27行提供所有支持
#include <cstring>

// #include <iostream>
//会引入一系列底层头文件，所有一般的工程都禁止使用iostream
// #include <ios>
// #include <ostream>
// #include <istream>
// #include <cstdio>     // 注意这里！
// #include <cstdlib>    // 很多实现会间接引入

//shared_memory技术是，速度最快适合高频大量数据的交换

typedef struct{
    int id;
    char name[128];
    int age;
    bool sex;
    // int signal;
}Student,*PStudent;
// void test_sharedmemory(){
//     pid_t pid = fork();
//     if (pid > 0){
//         int shm_id = shmget(ftok(".",1),sizeof(Student),IPC_CREAT | 0666);
//         //ftok函数，第一次参数必须是已经存在的文件路径(文件路径都是唯一的)，第二个参数是1~255的小整数，用于区分同一路径下的不同资源
//         //ftok会把两个参数结合起来计算出一个唯一的整数key，成功就返回key_t类型的整数(通常正数)，失败返回-1
//         //shmget的第二个参数表示这个共享内存的大小(字节)，这个大小一定要大于你后面放入数据的大小，否则会出现地址越界，也就是未定义行为！
//         //第三个参数是一个标志位由两组信息组成，1.访问权限 2.创建/控制标志
//         //IPC_CREAT表示如果共享内存不存在，就创建它，如果已经存在就直接返回它的ID
//         //0666和之前的一样，设置User Grep Others的权限为可读可写，不可执行
//         //整句含义：“创建（或获取）一块由 ftok(".", 1) 标识的共享内存，大小等于一个 Student 结构体，权限为 0666（所有人可读写）。返回共享内存标识符 shm_id。”
//
//         if (shm_id == -1){//标识符为-1就表示创建失败
//             std::printf("%s(%d)%s shmget failed!\n",__FILE__,__LINE__,__FUNCTION__);
//             std::exit(-1);
//         }
//         PStudent pstu = (PStudent)shmat(shm_id,nullptr,0);
//         //把共享内存映射到本进程的虚拟地址空间。 返回值就是映射后的首地址指针。实际上就是一个页表
//         //第一个参数是共享内存标识符，表示我要映射到那一块共享的实际内存上
//         //第二个参数一般都是null，让内核自己去找一块合适的地址(虚拟内存，这里表示的是Student大小的内存)，表示让操作系统自动决定要把共享内存映射到当前进程虚拟空间的哪一块位置。
//         //第三个标志位，0可读可写，SHM_RDONLY只读...
//         //得到的pstu就是这块虚拟地址的首地址，访问它时，实际上通过内核的页表机制访问那块共享的物理地址(真正的地址)
//         //               [物理内存中某块区域]共享内存
//         //                       ↑
//         //             ┌─────────┴─────────┐
//         //             │                   │
//         // [进程A的pstu虚拟地址0x7f...abc]   [进程B的pstu虚拟地址0x7f...def]
//
//         // printf("%p",pstu);//打印的是pstu的虚拟地址
//         pstu->id = 2025103620;
//         std::strcpy(pstu->name,"YK Emperor!");
//         pstu->age = 18;
//         pstu->sex = true;
//         pstu->signal = 1;
//
//         while (pstu->signal == 1)usleep(100000);
//         shmdt(pstu);
//         //分离共享内存，把之前通过 shmat() 映射到当前进程虚拟地址空间的那块共享内存解除映射。
//         //同时引用计数-1
//         shmctl(shm_id,IPC_RMID,nullptr);
//         //告诉内核：把 ID 为 shm_id 的共享内存段标记为删除（remove）。等最后一个进程 detach（shmdt()）后，彻底释放它的物理内存。
//         //第一个参数表示要处理的共享内存
//         //第二个参数表示要执行的命令，IPC_STAT：获取共享内存信息（把结果写入 buf），IPC_SET：修改共享内存属性（从 buf 读取新值）IPC_RMID：删除共享内存段（最常用）
//         //第三个参数就是上面的buf，可以是char [],int []也可以是struct struct []
//     }else if (pid == 0){
//
//         int shm_id = shmget(ftok(".",1),sizeof(Student),IPC_CREAT|0666);
//         if (shm_id == -1){
//             fprintf(stderr,"shmget failed!\n");
//             exit(-1);
//         }
//         PStudent pstu =  (PStudent)shmat(shm_id,nullptr,0);
//         while (pstu->signal != 1)usleep(10000);
//         fprintf(stdout,"GetStudent is:%d %s %d %s",pstu->id,pstu->name,pstu->age,pstu->sex == true?"male":"female");
//         pstu->signal=2;
//         shmdt(pstu);
//         shmctl(shm_id,IPC_RMID,nullptr);
//
//     }else{
//         fprintf(stderr,"fork failed!\n");
//     }
// }


//使用管道进行信号同步！
void test_sharedmemory(){
    int fds[2]={-1,-1};
    pipe(fds);
    pid_t pid = fork();
    if (pid > 0){
        int shm_id = shmget(ftok(".",1),sizeof(Student),IPC_CREAT | 0666);
        if (shm_id == -1){//标识符为-1就表示创建失败
            std::printf("%s(%d)%s shmget failed!\n",__FILE__,__LINE__,__FUNCTION__);
            std::exit(-1);
        }
        PStudent pstu = (PStudent)shmat(shm_id,nullptr,0);
        pstu->id = 2025103620;
        std::strcpy(pstu->name,"YK Emperor!");
        pstu->age = 18;
        pstu->sex = true;
        char message[512]="准备好了捏";
        read(fds[0],message,sizeof(message));
        shmdt(pstu);
        shmctl(shm_id,IPC_RMID,nullptr);
    }else if (pid == 0){

        int shm_id = shmget(ftok(".",1),sizeof(Student),IPC_CREAT|0666);
        if (shm_id == -1){
            fprintf(stderr,"shmget failed!\n");
            exit(-1);
        }
        PStudent pstu =  (PStudent)shmat(shm_id,nullptr,0);
        char buffer[512]="准备好了捏";
        write(fds[1],buffer,strlen(buffer)+1);
        fprintf(stdout,"GetStudent is:%d %s %d %s",pstu->id,pstu->name,pstu->age,pstu->sex == true?"male":"female");
        shmdt(pstu);
        // shmctl(shm_id,IPC_RMID,nullptr);
        //父进程已经告诉内核可以删掉这个共享内存了，只等引用技术=0。所以这里子进程不用重复告诉内核可以删掉这个共享内存
    }else{
        fprintf(stderr,"fork failed!\n");
    }
}
int main(){
    test_sharedmemory();
    return 0;
}