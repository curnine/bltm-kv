#include "kvstore.h"

// Walk the grouper chain to the owning TOP node (works for TOP/MIDDLE/DOWN).
static LIST_kv* top_of(LIST_kv* x)
{
	while (x && x->phfront[1]) x = x->phfront[1];
	return x;
}


KVstore::KVstore()
{
	LIST_kv* new_node = new LIST_kv;
	new_node->key = "";
	new_node->value = "";
	new_node->ing = DOWN;
	new_node->phbehind[0] = nullptr;
	new_node->phbehind[1] = nullptr;
	new_node->phfront[0] = nullptr;
	new_node->phfront[1] = nullptr;
	new_node->phfront[2] = nullptr;
	head = new_node;
	tail = head;
}

KVstore::~KVstore()
{
	LIST_kv* cur = head;
	while (cur != nullptr)
	{
		LIST_kv* next = cur->phbehind[0];
		delete cur;
		cur = next;
	}
}

void KVstore::file_reader(const std::string& filename)
{
	std::ifstream infile(filename);
	if (!infile.is_open())
	{
		std::cerr << "Failed to open file: " << filename << std::endl;
		return;
	}
	std::string line;
	size_t sum;
	std::getline(infile, line);
	/*
	std::vector<LIST_kv*> nodes;
	std::vector<std::string> valuess;
	*/
	if (line.empty())
	{
		infile.close();
		return;
	}
	sum = std::stoull(line);
	count = 0;
	change_sum = 0;
	LIST_kv* cur = head;
	if (sum > 125)
	{
		int i = 0;
		group_size = static_cast<uint16_t>(std::pow(sum, 1.0 / 3.0));
		std::vector<LIST_kv*> list(static_cast<size_t>(group_size) + 1, nullptr);
		while (std::getline(infile, line))
		{
			count++;
			size_t pos = (count - 1) % (static_cast<size_t>(group_size) * static_cast<size_t>(group_size));
			if (pos == 0)
			{
				i = 0;
				size_t delimiter_pos = line.find('=');
				if (delimiter_pos != std::string::npos)
				{
					std::string key = line.substr(0, delimiter_pos);
					std::string value = line.substr(delimiter_pos + 1);
					LIST_kv* new_node = new LIST_kv;
					new_node->key = key;
					new_node->value = value;
					new_node->ing = TOP;
					new_node->phbehind[0] = nullptr;
					new_node->phbehind[1] = nullptr;
					new_node->phfront[0] = cur;
					new_node->phfront[1] = nullptr;
					new_node->phfront[2] = list[0];
					if (list[0]) list[0]->phbehind[1] = new_node;   // 第一个 TOP 没有前驱
					list[0] = new_node;
					cur->phbehind[0] = new_node;
					cur = cur->phbehind[0];
					tail = list[0];
				}
			}
			else if (pos % static_cast<size_t>(group_size) == 1)
			{
				i++;
				size_t delimiter_pos = line.find('=');
				if (delimiter_pos != std::string::npos)
				{
					std::string key = line.substr(0, delimiter_pos);
					std::string value = line.substr(delimiter_pos + 1);
					LIST_kv* new_node = new LIST_kv;
					new_node->key = key;
					new_node->value = value;
					new_node->ing = MIDDLE;
					new_node->phbehind[0] = nullptr;
					new_node->phbehind[1] = nullptr;
					new_node->phfront[0] = cur;
					new_node->phfront[1] = list[0];
					new_node->phfront[2] = nullptr;
					if (i != 1)
					{
						list[i - 1]->phbehind[1] = new_node;
						new_node->phfront[2] = list[i - 1];
					}
					list[i] = new_node;
					cur->phbehind[0] = new_node;
					cur = cur->phbehind[0];
				}
			}
			else
			{
				size_t delimiter_pos = line.find('=');
				if (delimiter_pos != std::string::npos)
				{
					std::string key = line.substr(0, delimiter_pos);
					std::string value = line.substr(delimiter_pos + 1);
					LIST_kv* new_node = new LIST_kv;
					new_node->key = key;
					new_node->value = value;
					new_node->ing = DOWN;
					new_node->phbehind[0] = nullptr;
					new_node->phbehind[1] = nullptr;
					new_node->phfront[0] = cur;
					new_node->phfront[1] = list[i];
					new_node->phfront[2] = nullptr;
					cur->phbehind[0] = new_node;
					cur = cur->phbehind[0];
				}
			}
		}
	}
	else
		while (std::getline(infile, line))
		{
			count++;
			size_t delimiter_pos = line.find('=');
			if (delimiter_pos != std::string::npos)
			{
				std::string key = line.substr(0, delimiter_pos);
				std::string value = line.substr(delimiter_pos + 1);
				LIST_kv* new_node = new LIST_kv;
				new_node->key = key;
				new_node->value = value;
				new_node->ing = DOWN;
				new_node->phbehind[0] = nullptr;
				new_node->phbehind[1] = nullptr;
				new_node->phfront[1] = nullptr;
				cur->phbehind[0] = new_node;
				cur = cur->phbehind[0];
				tail = cur;
			}
		}
	infile.close();
	return;
}

bool KVstore::file_writer(const std::string& filename)
{
	std::ofstream outfile(filename);
	if (!outfile.is_open())
	{
		std::cerr << "Failed to open file: " << filename << std::endl;
		return false;
	}
	outfile << count << std::endl;
	LIST_kv* cur = head->phbehind[0];
	while (cur != nullptr)
	{
		if (cur->ing != DELed_TOP && cur->ing != DELed_MIDDLE && cur->ing != DELed_DOWN)
		{
			outfile << cur->key << "=" << cur->value << std::endl;
		}
		cur = cur->phbehind[0];
	}
	outfile.close();
	return static_cast<bool>(outfile);
}

void KVstore::WAL_read(std::string filename)
{
	std::ifstream infile(filename);
	if (!infile.is_open())
	{
		std::cerr << "Failed to open file: " << filename << std::endl;
		return;
	}
	std::string line;
	while (std::getline(infile, line))
	{
		if (line.empty()) continue;
		size_t eq = line.find('=');
		if (line.compare(0, 3, "put") == 0 && eq != std::string::npos && eq > 4)
			Put(line.substr(4, eq - 4), line.substr(eq + 1));
		else if (line.compare(0, 3, "del") == 0 && line.size() > 4)
			Del(line.substr(4));
	}
	infile.close();
	std::ofstream ofs(filename);  // 打开即清空
	ofs.close();
	return;
}

void KVstore::print() const
{
	LIST_kv* cur = head->phbehind[0];
	while (cur != nullptr)
	{
		if (cur->ing != DELed_TOP && cur->ing != DELed_MIDDLE && cur->ing != DELed_DOWN)
		{
			std::cout << "Key: " << cur->key << ", Value: " << cur->value << std::endl;
		}
		cur = cur->phbehind[0];
	}
	return;
}

LIST_kv* KVstore::search(LIST_kv* cur, std::string key, enum WAY way)
{
	int c = KVstore::jump(key, &cur);
	if (c == 1)
	{
		if (way == LEFT && (cur->ing == TOP || cur->ing == MIDDLE || cur->ing == DOWN))
		{
			std::cout << "key has been occupied\n";
			return nullptr;
		}
		return cur;
	}
	else
	{
		if (way == ON)
			return nullptr;
		return cur;
	}
}

int KVstore::jumpsize_turndown(std::string key,LIST_kv** p, LIST_kv** pt, bool flag, LIST_kv** cur)
{
	// Implementation for turning down jump size
	
	if (flag == true)
	{
		if((*p)->ing ==MIDDLE || (*p)->ing == DELed_MIDDLE)
		{
			*pt = (*p)->phbehind[1];          // 下一个节点（跳档）
			if ((*pt)->key == key)
			{
				*cur = *pt;
				return 1;                     // 已开户
			}
			else if ((*pt)->key < key)
			{
				*cur = *pt;
				return 2;                     // 已定位至前一位
			}
			*pt = (*pt)->phfront[0];
			if ((*pt)->key == key)
			{
				*cur = *pt;
				return 1;                     // 已开户
			}
			else if ((*pt)->key < key)
			{
				*cur = *pt;
				return 2;                     // 已定位至前一位
			}
			*p = (*p)->phbehind[0]; 
			if ((*p)->key == key)
			{
				*cur = *p;
				return 1;
			}
			else if ((*p)->key > key)
			{
				*cur = (*p)->phfront[0];
				return 2;
			}
			return 0;
		}
		*pt = (*p)->phbehind[1];          // 下一个节点（跳档）
		if ((*pt)->key == key)
		{
			*cur = *pt;
			return 1;                     // 已开户
		}
		else if ((*pt)->key < key)
		{
			*cur = *pt;
			return 2;                     // 已定位至前一位
		}
		*pt = (*pt)->phfront[0];          // 往回一个节点（跳档）
		if ((*pt)->key == key)
		{
			*cur = *pt;
			return 1;
		}
		else if ((*pt)->key < key)
		{
			*cur = *pt;
			return 2;                     // 已定位至前一位
		}
		*pt = (*pt)->phfront[1];
		if ((*pt)->key == key)
		{
			*cur = *pt;
			return 1;
		}
		else if ((*pt)->key < key)
		{
			*cur = *pt;
			return 2;                     // 已定位至前一位
		}
		while ((*p)->ing == DOWN || (*p)->ing == DELed_DOWN||(*p)->ing == DELed_TOP || (*p)->ing == TOP)
		{
			*p = (*p)->phbehind[0];       // 逐位走，直到非 down 停
			if ((*p)->key == key)
			{
				*cur = *p;
				return 1;
			}
			else if ((*p)->key > key)
			{
				*cur = (*p)->phfront[0];  // 越过 → 回一位定位前一位
				return 2;
			}
		}
	}
	else
	{
		if ((*pt)->ing == MIDDLE || (*pt)->ing == DELed_MIDDLE)
		{
			*p = (*pt)->phfront[2];          // 往前一个节点（grouper）
			*p = (*p)->phbehind[0];           // 再往左一位（last_one）
			if ((*p)->key == key)
			{
				*cur = *p;
				return 1;
			}
			else if ((*p)->key > key)        // p 在 key 右边
			{
				*cur = (*p)->phfront[0];     // ✅ 回退一位 = 前一位
				return 2;
			}
			*pt = (*pt)->phfront[0];         // pt 往左一位
			if ((*pt)->key == key)
			{
				*cur = *pt;
				return 1;
			}
			else if ((*pt)->key < key)       // pt 在 key 左边
			{
				*cur = *pt;                  // ✅ 本身就是前一位
				return 2;
			}
			return 0;
		}
		*p = (*pt)->phfront[2];          
		while ((*p)->ing == DOWN || (*p)->ing == DELed_DOWN)
		{
			*p = (*p)->phbehind[0];       // 逐位走
			if ((*p)->key == key)
			{
				*cur = *p;
				return 1;
			}
			else if ((*p)->key > key)
			{
				*cur = (*p)->phfront[0];
				return 2;
			}
		}
		*pt = (*pt)->phfront[0];          // 往回一个节点
		if ((*pt)->key == key)
		{
			*cur = *pt;
			return 1;
		}
		else if ((*pt)->key < key)
		{
			*cur = *pt;
			return 2;
		}
		*pt = (*pt)->phfront[1];
		if ((*pt)->key == key)
		{
			*cur = *pt;
			return 1;
		}
		else if ((*pt)->key < key)
		{
			*cur = *pt;
			return 2;
		}
	}
	return 0;
}

int KVstore::jump(std::string key, LIST_kv** cur)
{
	if (tail->key > key)
	{
		LIST_kv* p = head;          // 从链表头开始走
		while (p&&(p->ing == DOWN || p->ing == DELed_DOWN))
		{
			p = p->phbehind[0];       // 逐位走
			if (p->key == key)
			{
				*cur = p;
				return 1;
			}
			else if (p->key > key)
			{
				*cur = p->phfront[0];
				return 2;
			}
		}
		if (!p)
		{
			*cur = p;
			return 0;
		}
		LIST_kv* next1;
		LIST_kv* pt = tail;        //从链表尾开始走
		LIST_kv* last1;
		int i;
		while (p->key < pt->key)
		{
			i = -1;
			if (p->key == key)
			{
				*cur = p;
				return 1;               // 已开户
			}
			else if (pt->key == key)
			{
				*cur = pt;
				return 1;               // 已开户
			}
			if (p->ing == TOP || p->ing == DELed_TOP || p->ing == MIDDLE || p->ing == DELed_MIDDLE)
			{
				next1 = p->phbehind[1];
				last1 = pt->phfront[2];
				if (next1->key < key && last1->key > key)
				{
					p = next1;
					pt = last1;
				}
				else if (next1->key == key)
				{
					*cur = next1;
					return 1;               // 已开户
				}
				else if (last1->key == key)
				{
					*cur = last1;
					return 1;               // 已开户
				}
				else if (next1->key > key)
				{
					if ((i = jumpsize_turndown(key,&p, &pt, true, cur)))
					{
						if (i == 1)return 1;
						else if (i == 2) return 2;                   //定位至前一项
					}
				}
				else if (next1->key < key && last1->key < key)
				{
					if ((i = jumpsize_turndown(key,&p, &pt, false, cur)))
					{
						if (i == 1)return 1;
						else if (i == 2) return 2;
					}
				}
			}
			else if (p->ing == DOWN || p->ing == DELed_DOWN)
			{
				next1 = p->phbehind[0];
				last1 = pt->phfront[0];
				if (next1->key < key && last1->key > key)
				{
					p = next1;
					pt = last1;
				}
				else if (next1->key == key)
				{
					*cur = next1;
					return 1;               // 已开户
				}
				else if (last1->key == key)
				{
					*cur = last1;
					return 1;               // 已开户
				}
				else if (next1->key > key)
				{
					*cur = p;
					return 2;          //已定位至前一位
				}
				else if (last1->key < key)
				{
					*cur = last1;
					return 2;         //已定位至前一位
				}
			}
		}
		return 0;
	}
	else if (tail->key == key)
	{
		*cur = tail;
		return 1;
	}
	else {
		LIST_kv* p = tail;
		while (p->phbehind[0])
		{
			LIST_kv* next1;
			next1 = p->phbehind[0];
			if (next1->key < key)
			{
				p = next1;
			}
			else if (next1->key == key)
			{
				*cur = next1;
				return 1;         //已开户
			}
			else
			{
				*cur = p;
				return 2;
			}
		}
		*cur = p;
		return 0;               //已到链表尾
	}
}

bool KVstore::Put(const std::string& key, const std::string& value)
{
	LIST_kv* cur = nullptr;
	cur = KVstore::search(cur, key, LEFT);
	if (cur == nullptr) return false;

	LIST_kv* new_node = new LIST_kv;
	new_node->key = key;
	new_node->value = value;
	new_node->ing = DOWN;
	new_node->phbehind[0] = nullptr;
	new_node->phbehind[1] = nullptr;
	new_node->phfront[0] = cur;
	new_node->phfront[1] = cur->phfront[1];     // 继承，jump 会兜底
	new_node->phfront[2] = nullptr;             // DOWN 的 last_list 为 nullptr

	if (cur->phbehind[0] == nullptr) {
		cur->phbehind[0] = new_node;
		top_of(cur)->grouper_change_sum += 2;
		if (top_of(cur)->grouper_change_sum > max_change_sum) {
			max_change_sum = top_of(cur)->grouper_change_sum;
		}
		count++; change_sum+=2;
		return true;
	}

	LIST_kv* sec = cur->phbehind[0];
	new_node->phbehind[0] = sec;
	sec->phfront[0] = new_node;
	cur->phbehind[0] = new_node;
	top_of(cur)->grouper_change_sum += 2;
	if (top_of(cur)->grouper_change_sum > max_change_sum) {
		max_change_sum = top_of(cur)->grouper_change_sum;
	}
	count++; change_sum+=2;
	return true;
}

bool KVstore::Get(const std::string& key, std::string& out)
{
	LIST_kv* cur = head;
	cur = KVstore::search(cur, key, ON);
	if (cur == nullptr) return false;
	if (cur->ing == DELed_TOP || cur->ing == DELed_MIDDLE || cur->ing == DELed_DOWN)
	{
		std::cout << "key has been deleted\n";
		return false;
	}
	out = cur->value;
	return true;
}

bool KVstore::Del(const std::string& key)
{
	LIST_kv* cur = head;
	cur = KVstore::search(cur, key, ON);
	if (cur == nullptr) { std::cout << "key not found\n"; return false; }
	if (cur->ing == TOP) {
		cur->ing = DELed_TOP;
		count--;
		top_of(cur)->grouper_change_sum ++;
		if (top_of(cur)->grouper_change_sum > max_change_sum) {
			max_change_sum = top_of(cur)->grouper_change_sum;
		}
		change_sum++;
	}
	else if (cur->ing == MIDDLE) {
		cur->ing = DELed_MIDDLE;
		count--;
		top_of(cur)->grouper_change_sum += 2;
		if (top_of(cur)->grouper_change_sum > max_change_sum) {
			max_change_sum = top_of(cur)->grouper_change_sum;
		}
		change_sum++;
	}
	else if (cur->ing == DOWN)
	{
		cur->ing = DELed_DOWN;
		count--;
		top_of(cur)->grouper_change_sum += 2;
		if (top_of(cur)->grouper_change_sum > max_change_sum) {
			max_change_sum = top_of(cur)->grouper_change_sum;
		}
		change_sum++;
	}
	else
	{
		std::cout << "key has been deleted\n";
		return false;
	}
	return true;
}

void KVstore::reset_list(std::string new_filename)
{
	LIST_kv* cur = head->phbehind[0];
	std::ofstream outfile(new_filename);
	if (!outfile.is_open())
	{
		std::cerr << "Failed to open file: " << new_filename << std::endl;
		return;
	}
	outfile << count << std::endl;
	while (cur != nullptr)
	{
		LIST_kv* temp = cur;
		cur = cur->phbehind[0];
		if (temp->ing != DELed_TOP && temp->ing != DELed_MIDDLE && temp->ing != DELed_DOWN)
		{
			outfile << temp->key << "=" << temp->value << std::endl;
		}
		delete temp;
	}
	outfile.close();
	head->phbehind[0] = nullptr;
	change_sum = 0;
	count = 0;
	group_size = 0;
	return;
}

bool KVstore::need_rebuild() const
{
	return (change_sum > static_cast<int>(group_size) * static_cast<int>(group_size) * 60)||(max_change_sum > static_cast<int>(group_size) * static_cast<int>(group_size) * 16 );
}

void KVstore::clear_change()
{
	change_sum = 0;
	max_change_sum = 0;
}
