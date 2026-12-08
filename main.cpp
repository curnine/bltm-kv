#include "kvstore.h"
#include <sys/mman.h>

int main()
{
	KVstore kvs;
	pid_t pid = -1;
	int* n = static_cast<int*>(mmap(NULL, sizeof(int),
		PROT_READ | PROT_WRITE,
		MAP_SHARED | MAP_ANONYMOUS, -1, 0));
	if (n == MAP_FAILED) { perror("mmap"); exit(1); }
	*n = 0;
	kvs.file_reader("data.txt");
	std::ofstream outfile("WAL.log.txt", std::ios::app);
	std::ofstream outfile2("WAL.log1.txt", std::ios::app);
	while (1)
	{
		if (kvs.need_rebuild()) {
			pid = fork();*n = 1;
		}
		if (pid>0&&*n==1)
		{                                 
			kvs.reset_list("newdata.txt");
			rename("data.txt", "newdata1.txt");
			rename("newdata.txt","data.txt");
			rename("newdata1.txt", "newdata.txt");
			usleep(20000);
			*n = 2;
		}
		if (*n == 2&&pid>0)
		{
			kvs.file_reader("data.txt");
			kvs.WAL_read("WAL.log1.txt");
			outfile2.close();
			outfile.close();
			outfile.clear();
			outfile2.clear();
			rename("WAL.log.txt", "WAL.log0.txt");
			rename("WAL.log1.txt", "WAL.log.txt");
			rename("WAL.log0.txt", "WAL.log1.txt");
			outfile.open("WAL.log.txt", std::ios::app);
			*n = 3;
			pid = -1;
		}
		if ((*n != 0 && pid == 0) || *n == 0||*n==3)
		{
			if (*n ==3&&pid==0)
			{
				outfile2.close();
				outfile.close();
				*n = 0;
				return 0;
				/*outfile2.close();
				outfile.close();
				outfile.clear();
				outfile2.clear();
				outfile.open("WAL.log.txt", std::ios::app);
				outfile2.open("WAL.log1.txt", std::ios::app);*/
			}
			/*if (*n == 2 && pid == 0)
			{
				usleep(30000);
			}*/
			std::string command;
			if (!(std::cin >> command)) break;
			if (command == "put")
			{
				outfile << "put";
				std::string key, value;
				std::cin >> key >> value;
				outfile << " " << key << "=" << value << std::endl;
				if (*n != 0) outfile2 << "put" << " " << key << "=" << value << std::endl;
				if (kvs.Put(key, value))
					std::cout << "Put operation successful\n";
				else
					std::cout << "Put operation failed\n";
			}
			else if (command == "get")
			{
				std::string key, value;
				std::cin >> key;
				if (kvs.Get(key, value))
					std::cout << "Value: " << value << std::endl;
				else
					std::cout << "Get operation failed\n";
			}
			else if (command == "del")
			{
				outfile << "del";
				std::string key;
				std::cin >> key;
				outfile << " " << key << std::endl;
				if (*n != 0) outfile2 << "del" << " " << key << std::endl;
				if (kvs.Del(key))
					std::cout << "Delete operation successful\n";
				else
					std::cout << "Delete operation failed\n";
			}
			else if (command == "print")
			{
				kvs.print();
			}
			else if (command == "reset")
			{
				kvs.reset_list("data.txt");
				std::cout << "Reset operation completed\n";
			}
			else if (command == "exit")
			{
				break;
			}
			else
			{
				std::cout << "Unknown command\n";
			}
			if ((*n == 3 || *n == 2) && pid == 0) {
				outfile2.close();
				outfile.close();
				*n = 0;
				return 0;
			}
		}
	}
	outfile2.close();
	outfile.close();
	return 0;
}