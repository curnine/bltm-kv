#include "kvstore.h"
#include <sys/mman.h>
#include <unistd.h>
#include <sys/wait.h>
#include <filesystem>

int main()
{
	KVstore kvs;
	pid_t pid = -1;
	int* n = static_cast<int*>(mmap(NULL, sizeof(int),
		PROT_READ | PROT_WRITE,
		MAP_SHARED | MAP_ANONYMOUS, -1, 0));
	if (n == MAP_FAILED) { perror("mmap"); exit(1); }
	*n = 0;
	std::ofstream outfile("WAL.log.txt", std::ios::app);
	std::ofstream outfile2("WAL.log1.txt", std::ios::app);
	kvs.file_reader("data.txt");
	kvs.WAL_read("WAL.log.txt");
	kvs.clear_change();
	while (1)
	{
		if (pid == -1 && kvs.need_rebuild()) {
			*n = 1;
			pid = fork();
			if (pid == 0) {
				kvs.reset_list("temp.txt");
				rename("data.txt", "temp1.txt");
				rename("temp.txt", "data.txt");
				rename("temp1.txt", "temp.txt");
				__atomic_store_n(n, 2, __ATOMIC_RELEASE);
				_exit(0);
			}
			if (pid < 0) { perror("fork"); *n = 0; }
		}
		if (*n == 2 && pid > 0) {
			kvs.file_reader("data.txt");
			kvs.WAL_read("WAL.log1.txt");
			kvs.clear_change();
			outfile.close();
			outfile.open("WAL.log.txt", std::ios::trunc);
			outfile.close();
			outfile.open("WAL.log.txt", std::ios::app);
			outfile2.close();
			outfile2.open("WAL.log1.txt", std::ios::trunc);
			outfile2.close();
			outfile2.open("WAL.log1.txt", std::ios::app);
			waitpid(pid, NULL, 0);
			*n = 0;
			pid = -1;
		}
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
			kvs.reset_list("temp.txt");
			std::cout << "Reset operation completed\n";
		}
		else if (command == "exit")
		{
			if (pid > 0) { waitpid(pid, NULL, 0); pid = -1; }
			remove("temp.txt");
			if (link("data.txt", "temp.txt") != 0) { /* 第一次启动没有 data.txt，没备份可做 */ }
			if(kvs.file_writer("data.txt.temp"))
			{
				rename("data.txt.temp", "data.txt");
			}
			outfile2.close();
			outfile.close();
			std::ofstream ofs("WAL.log.txt", std::ios::trunc);
			ofs.close();
			break;
		}
		else
		{
			std::cout << "Unknown command\n";
		}
	}
	if (pid > 0) waitpid(pid, NULL, 0);
	outfile2.close();
	outfile.close();
	return 0;
}