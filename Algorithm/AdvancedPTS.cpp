#include <stdio.h>
#include <stdlib.h>
#include <iostream>
#include <sstream>
#include <fstream>
#include <string.h>
#include <time.h>
#include <ctime>
#include <vector>
#include <string.h>
#include <algorithm>
#include <random>
#include <cfloat>
#include <climits>
#include <cmath>

#define double_max DBL_MAX
#define double_min DBL_MIN
#define int_max INT_MAX
#define int_min INT_MIN

using namespace std;
default_random_engine rng(rand());

struct Node {
	double dist;  // 距离信息
	int ver;      // 顶点信息
	Node* next;   // 指向下一个节点
};
struct LinkedList {
	Node* head;   // 链表头部的节点
	LinkedList() : head(nullptr) {}  // 初始化时链表为空
	// 添加节点到链表，并且按照 dist 递增顺序插入
	void addNode(double dist, int ver) {
		Node* newNode = new Node();
		newNode->dist = dist;
		newNode->ver = ver;
		newNode->next = nullptr;
		// 如果链表为空，直接插入为头节点
		if (head == nullptr) {
			head = newNode;
			return;
		}
		// 如果新节点的 dist 小于头节点的 dist，将新节点插入到头部
		if (dist < head->dist) {
			newNode->next = head;
			head = newNode;
			return;
		}
		// 遍历链表找到插入点
		Node* current = head;
		while (current->next != nullptr && current->next->dist < dist) {
			current = current->next;
		}
		// 插入节点到正确位置
		newNode->next = current->next;
		current->next = newNode;
	}

	// 删除链表中 ver 为 outver 的节点
	void deleteNode(int outver) {
		if (head == nullptr) return;  // 链表为空，直接返回
		// 如果要删除的节点是头节点
		if (head->ver == outver) {
			Node* temp = head;
			head = head->next;
			delete temp;
			return;
		}
		// 遍历链表找到要删除的节点
		Node* current = head;
		while (current->next != nullptr && current->next->ver != outver) {
			current = current->next;
		}
		// 如果找到了要删除的节点
		if (current->next != nullptr) {
			Node* temp = current->next;
			current->next = temp->next;  // 将当前节点的 next 指向要删除节点的下一个节点
			delete temp;  // 释放删除的节点
		}
	}

	// 更新链表，删除 ver = outver 的节点，插入 ver = inver 的新节点，按 dist 排序
	void updateNode(double newDist, int outver, int inver) {
		// 删除 outver 的节点
		deleteNode(outver);
		// 插入 inver 的新节点
		addNode(newDist, inver);
	}

	// 访问链表中第 j 个节点
	Node* getNode(int j) {
		Node* temp = head;
		int count = 0;

		while (temp != nullptr) {
			if (count == j) {
				return temp;
			}
			temp = temp->next;
			count++;
		}
		return nullptr;  // 如果 j 超出了链表长度，返回 nullptr
	}

	// 打印链表中的节点
	void printList() const {
		Node* temp = head;
		while (temp != nullptr) {
			std::cout << "Node(ver: " << temp->ver << ", dist: " << temp->dist << ", next: "
				<< (temp->next ? std::to_string(temp->next->ver) : "null") << ")" << std::endl;
			temp = temp->next;
		}
	}

	void clearList() {
		while (head != nullptr) {
			Node* temp = head;
			head = head->next;
			delete temp;
		}
	}

	// 析构函数释放链表的节点
	~LinkedList() {
		while (head != nullptr) {
			Node* temp = head;
			head = head->next;
			delete temp;
		}
	}
};
struct Pair {
	int inver;
	int outver;
};
struct Einfo {
	int ver;
	double e;
};
struct DiffInfo {
	int in;
	int out;
	double diff;
	int cv;
};
struct Elite {
	bool* solu;
	double obj;
	double* mind;//每个点到解的最小距离
	int mind_e_obj_num;//所选点中mind=obj的点数量
	int* mind_e_obj_ver;//所选点中mind=obj的点的集合
	int** antv_mind; //记录点的mind对应的另一边点，可能不止一个，最大有k个
	int* antv_num;//记录mind对应的另一边点的个数
	int** vertex;//各组的点集合
	int* address;//各组点的位置
	int* selnum;//各组当前选择了多少个点
};
struct EliteScore {
	double score;
	int ver;
};
bool compareElite(const Elite& a, const Elite& b) {
	return a.obj > b.obj; // Descending order
}
bool compareByE(const Einfo& a, const Einfo& b) {//递增
	return a.e < b.e;
}
bool compareEliteScore(const EliteScore& a, const EliteScore& b) {
	return a.score > b.score; // Descending order
}
bool areAlmostEqual(double a, double b) {
	return fabs(a - b) < 1e-15;
}

/*************** Graph Information ***************/
int ver_num;//the number of elements
int k_num;//the number of selected elements
int* lower_k;
int* upper_k;
int sum_lower_k = 0;
int sum_upper_k = 0;
int feature_num;
double** cor;
double** weight;
int category_num;
int* category;//the category of each elements
int* rand_cat;//打乱后的一个category id 排列
double* ver_ratio;//每个小组的点所占总点数的比例
int* setsize;//每个小组的点数

/*************** About Solution ***************/
bool* solu; double obj; double evalue;//0-1解，目标值，U 和 U/V
bool* best_solu;
double* mind; double* best_mind;//每个点到解的最小距离
int mind_e_obj_num;//所选点中mind=obj的点数量
int best_mind_e_obj_num;
int* mind_e_obj_ver;//所选点中mind=obj的点的集合
int** antv_mind; //记录点的mind对应的另一边点，可能不止一个，最大有k个
int* antv_num;//记录mind对应的另一边点的个数
int** vertex;//各组的点集合
int* address;//各组点的位置
int* selnum;//各组当前选择了多少个点
int** best_vertex; int* best_address; int* best_selnum;
int* RCL1;//约束候选点
int RCL1_num;//当前约束候选点数
double max_mind1, max_mind2, max_mind;//未选点到解最小距离的最大值
double* cmax_mind;//各组未选点到解最小距离的最大值

/*************** Elite Solution ***************/
Elite* elite;
int elite_num = 8;
//elite保存八个，elite_num保存每轮最优，elite_num+1保存正向
int* flip_freq;
int* elite_freq;
int cur_elite_num;
double* score;
int max_flip_freq = 1;
EliteScore* elite_score;

/*************** Path Relinking ***************/
int* overnum;
int* lacknum;
int ita_para1 = 3, ita_para2 = 3;

/*************** Swap Operator ***************/
int* x; int* y;//x为outver,y为inver对应的数组
int x_num, y_num;//备选点的数量

/*************** Tabu Search ***************/
int iter;//current iteration number
int** H;//tabulist
int max_non_imp_iter = 300;
int max_tabu_iter = 1000;
int tenure;//tabu length
int** Snum;
double tabup1 = 0.1; int tabup2 = 5;

/*************** Probabilistic Tabu Search ***************/
DiffInfo* dinfo;

/*************** Parameter Used ***************/
double starting_time, finishing_time;
double alpha = 1.0;
double best_obj_all;//全部的最优
double best_obj_fea;//可行的最优
double best_this_all;//全部的本轮最优
double best_this_fea;//可行的本轮最优

//统计算例的行数和点数
int Count_Line_And_Column(string filename, int& columns) {
	ifstream file(filename);
	if (!file.is_open()) {
		cout << "Can not open the instance " << filename << endl;
		exit(0);
	}
	int lineCount = 0;
	string line;
	// 读取第一行以统计列数
	if (getline(file, line)) {
		lineCount++;
		istringstream ss(line);
		string cell;
		columns = 0;
		while (getline(ss, cell, ',')) {
			columns++;
		}
	}
	else {
		cout << "The file " << filename << " is empty!!!" << endl;
		exit(0);
	}
	// 逐行读取文件内容并统计行数
	while (getline(file, line)) {
		lineCount++;
	}
	file.close();
	if (columns >= 4) { columns -= 2; }
	else { cout << "The coordinate number is less than 2!!" << endl; exit(0); }
	return lineCount;
}

//创建与算例相关的数组
void Build_Array_Ins(string input_file) {
	ver_num = Count_Line_And_Column(input_file, feature_num);//确定点数，有几行就有多少点
	cout << "ver_num = " << ver_num << endl;
	weight = new double* [ver_num];
	cor = new double* [ver_num];
	for (int i = 0; i < ver_num; i++) {
		weight[i] = new double[ver_num];
		cor[i] = new double[feature_num];
	}
	category = new int[ver_num];
}

//读文件
void Read_File(string input_file) {
	//open the file
	ifstream file(input_file);
	if (!file.is_open()) {
		cout << "Can not open the instance " << input_file << endl;
		exit(0);
	}
	string line;
	while (getline(file, line)) {
		istringstream ss(line);
		string cell;
		getline(ss, cell, ',');
		int num = stoi(cell);
		getline(ss, cell, ',');
		category[num] = stoi(cell);
		int fid = 0;
		while (getline(ss, cell, ',')) {
			cor[num][fid] = stod(cell);
			fid++;
		}
	}
	/*cout << category[8] << endl;
	cout << cor[8][0] << endl;
	cout << cor[8][1] << endl;
	cout << cor[8][2] << endl;
	cout << cor[8][3] << endl;
	cout << cor[8][4] << endl;
	cout << cor[8][5] << endl;
	system("pause");*/
	file.close();
	category_num = 0;
	for (int i = 0; i < ver_num; i++) {
		if (category[i] > category_num) { category_num = category[i]; }
	}
	category_num++;
	cout << "category_num = " << category_num << endl;
	ver_ratio = new double[category_num];
	setsize = new int[category_num];
	rand_cat = new int[category_num];
	for (int i = 0; i < category_num; i++) {
		setsize[i] = 0;
		rand_cat[i] = i;
	}
	for (int i = 0; i < category_num; i++) {
		for (int j = 0; j < ver_num; j++) {
			if (category[j] == i) {
				setsize[i]++;
			}
		}
	}
	cout << "ver_ratio = ";
	for (int i = 0; i < category_num; i++) {
		ver_ratio[i] = (double)setsize[i] / ver_num;//根据各类点比例确定选择比例
		cout << ver_ratio[i] << ", ";
		ver_ratio[i] = (double)1 / category_num;//各类点均分k_num
	}
	cout << endl;
	cout << "setsize = ";
	for (int i = 0; i < category_num; i++) {
		cout << setsize[i] << ", ";
	}
	cout << endl;
}

//计算欧氏距离
void Euclidean_Dist(double** weight) {
	for (int i = 0; i < ver_num - 1; i++) {
		for (int j = i + 1; j < ver_num; j++) {
			double square_sum = 0.0;
			for (int f = 0; f < feature_num; f++) {
				square_sum += pow(cor[i][f] - cor[j][f], 2);
			}
			weight[i][j] = sqrt(square_sum);
			weight[j][i] = weight[i][j];
		}
	}
}

//确定k_i的上下界
void Set_k_Each_Category() {
	cout << "k_num = " << k_num << endl;
	lower_k = new int[category_num];
	upper_k = new int[category_num];
	for (int i = 0; i < category_num; i++) {
		lower_k[i] = floor(ver_ratio[i] * k_num);
		upper_k[i] = ceil(ver_ratio[i] * k_num);
		cout << "k_" << i << ": [" << lower_k[i] << ", " << upper_k[i] << "]" << endl;
		sum_lower_k += lower_k[i];
		sum_upper_k += upper_k[i];
		if (lower_k[i] > setsize[i]) { cout << "error: the lower can not meet!!" << endl; exit(0); }
	}
}

//创建与解相关的数组
void Build_Array_Solu() {
	solu = new bool[ver_num]; best_solu = new bool[ver_num];
	mind = new double[ver_num]; best_mind = new double[ver_num];
	antv_mind = new int* [ver_num]; antv_num = new int[ver_num];
	for (int i = 0; i < ver_num; i++) {
		antv_mind[i] = new int[k_num];
	}
	RCL1 = new int[ver_num];
	vertex = new int* [category_num]; address = new int[ver_num]; selnum = new int[category_num];
	best_vertex = new int* [category_num]; best_address = new int[ver_num]; best_selnum = new int[category_num];
	for (int i = 0; i < category_num; i++) {
		vertex[i] = new int[ver_num];
		best_vertex[i] = new int[ver_num];
	}
	cmax_mind = new double[category_num];
	mind_e_obj_ver = new int[k_num];
}

//与解相关的初始值设置
void Set_Initial_Value_best() {
	best_obj_fea = double_max;
	for (int i = 0; i < ver_num; i++) {
		best_solu[i] = 0;
		best_mind[i] = double_max;
	}
	best_mind_e_obj_num = 0;
	for (int i = 0; i < category_num; i++) {
		best_selnum[i] = 0;
	}
	for (int i = 0; i < category_num; i++) {
		int id = 0;
		for (int j = 0; j < ver_num; j++) {
			if (category[j] == i) {
				best_vertex[i][id] = j; best_address[j] = id;
				id++;
			}
		}
	}
}

//与解相关的数组的初始值设置（add）
void Set_Initial_Value() {
	obj = double_max;
	for (int i = 0; i < ver_num; i++) {
		solu[i] = 0;
		mind[i] = double_max;
		RCL1[i] = -1;
	}
	mind_e_obj_num = 0;
	for (int i = 0; i < k_num; i++) {
		mind_e_obj_ver[i] = -1;
	}
	for (int i = 0; i < ver_num; i++) {
		antv_num[i] = 0;
		for (int j = 0; j < k_num; j++) {
			antv_mind[i][j] = -1;
		}
	}
	for (int i = 0; i < category_num; i++) {
		selnum[i] = 0;
	}
	for (int i = 0; i < category_num; i++) {
		int id = 0;
		for (int j = 0; j < ver_num; j++) {
			if (category[j] == i) {
				vertex[i][id] = j; address[j] = id;
				id++;
			}
		}
	}
	max_mind1 = 0 - double_max; max_mind2 = 0 - double_max; max_mind = 0 - double_max;
	for (int i = 0; i < category_num; i++) {
		cmax_mind[i] = 0 - double_max;
	}
}

//elite solution数组创建
void Build_Array_Elite() {
	elite = new Elite[elite_num + 2];
	for (int i = 0; i < elite_num + 2; i++) {
		elite[i].solu = new bool[ver_num];
		elite[i].obj = 0;
		elite[i].mind = new double[ver_num];
		elite[i].mind_e_obj_num = 0;
		elite[i].mind_e_obj_ver = new int[k_num];
		elite[i].antv_mind = new int* [ver_num];
		for (int j = 0; j < ver_num; j++) {
			elite[i].antv_mind[j] = new int[k_num];
		}
		elite[i].antv_num = new int[ver_num];
		elite[i].vertex = new int* [category_num];
		for (int j = 0; j < category_num; j++) {
			elite[i].vertex[j] = new int[setsize[j]];
		}
		elite[i].address = new int[ver_num];
		elite[i].selnum = new int[category_num];
	}
	flip_freq = new int[ver_num];
	elite_freq = new int[ver_num];
	score = new double[ver_num];
	elite_score = new EliteScore[ver_num];
}

//elite solution 初始值设置
void Set_Initial_Value_Elite() {
	cur_elite_num = 0;
	for (int i = 0; i < elite_num + 2; i++) {
		elite[i].obj = 0;
		elite[i].mind_e_obj_num = 0;
		for (int j = 0; j < ver_num; j++) {
			elite[i].solu[j] = 0;
			elite[i].mind[j] = 0 - double_max;
			for (int m = 0; m < k_num; m++) {
				elite[i].antv_mind[j][m] = -1;
			}
			elite[i].antv_num[j] = 0;
			elite[i].address[j] = 0;
		}
		for (int j = 0; j < k_num; j++) {
			elite[i].mind_e_obj_ver[j] = -1;
		}
		for (int j = 0; j < category_num; j++) {
			elite[i].selnum[j] = 0;
			for (int m = 0; m < setsize[j]; m++) {
				elite[i].vertex[j][m] = 0;
			}
		}
	}
	for (int i = 0; i < ver_num; i++) {
		flip_freq[i] = 0;
		elite_freq[i] = 0;
		score[i] = 0;
		elite_score[i].score = 0;
		elite_score[i].ver = i;
	}
}

//将当前解保存到第i个elite中
void Copy_Solu_to_Elite(int i) {
	elite[i].obj = obj;
	elite[i].mind_e_obj_num = mind_e_obj_num;
	for (int j = 0; j < ver_num; j++) {
		elite[i].solu[j] = solu[j];
		elite[i].mind[j] = mind[j];
		elite[i].antv_num[j] = antv_num[j];
		for (int m = 0; m < antv_num[j]; m++) {
			elite[i].antv_mind[j][m] = antv_mind[j][m];
		}
		elite[i].address[j] = address[j];
	}
	for (int j = 0; j < k_num; j++) {
		elite[i].mind_e_obj_ver[j] = mind_e_obj_ver[j];
	}
	for (int j = 0; j < category_num; j++) {
		elite[i].selnum[j] = selnum[j];
		for (int m = 0; m < setsize[j]; m++) {
			elite[i].vertex[j][m] = vertex[j][m];
		}
	}
}

//将第i个elite保存到当前解中
void Copy_Elite_to_Solu(int i) {
	obj = elite[i].obj;
	mind_e_obj_num = elite[i].mind_e_obj_num;
	for (int j = 0; j < ver_num; j++) {
		solu[j] = elite[i].solu[j];
		mind[j] = elite[i].mind[j];
		antv_num[j] = elite[i].antv_num[j];
		for (int m = 0; m < antv_num[j]; m++) {
			antv_mind[j][m] = elite[i].antv_mind[j][m];
		}
		address[j] = elite[i].address[j];
	}
	for (int j = 0; j < k_num; j++) {
		mind_e_obj_ver[j] = elite[i].mind_e_obj_ver[j];
	}
	for (int j = 0; j < category_num; j++) {
		selnum[j] = elite[i].selnum[j];
		for (int m = 0; m < setsize[j]; m++) {
			vertex[j][m] = elite[i].vertex[j][m];
		}
	}
}

//将第i个elite保存到当前解中
void Copy_Elite_to_Elite(int i, int jj) {
	elite[jj].obj = elite[i].obj;
	elite[jj].mind_e_obj_num = elite[i].mind_e_obj_num;
	for (int j = 0; j < ver_num; j++) {
		elite[jj].solu[j] = elite[i].solu[j];
		elite[jj].mind[j] = elite[i].mind[j];
		elite[jj].antv_num[j] = elite[i].antv_num[j];
		for (int m = 0; m < elite[i].antv_num[j]; m++) {
			elite[jj].antv_mind[j][m] = elite[i].antv_mind[j][m];
		}
		elite[jj].address[j] = elite[i].address[j];
	}
	for (int j = 0; j < k_num; j++) {
		elite[jj].mind_e_obj_ver[j] = elite[i].mind_e_obj_ver[j];
	}
	for (int j = 0; j < category_num; j++) {
		elite[jj].selnum[j] = elite[i].selnum[j];
		for (int m = 0; m < setsize[j]; m++) {
			elite[jj].vertex[j][m] = elite[i].vertex[j][m];
		}
	}
}

//更新elite solution
double max_simi_para = 0.75;
void Elite_Update() {
	//检测有没有一样的解
	int identical_flag = 0;//没有一样解
	int similiar = -1;
	double max_sim = 0;
	for (int i = 0; i < cur_elite_num; i++) {
		int sum = 0;
		for (int j = 0; j < category_num; j++) {
			for (int m = 0; m < selnum[j]; m++) {
				int ver = vertex[j][m];
				if (elite[i].solu[ver] == 1) { sum++; }
			}
		}
		if (sum == k_num) { identical_flag = 1; break; }
		else if (double(sum) / k_num >= max_simi_para) {
			if (max_sim < double(sum) / k_num) {
				identical_flag = 2;
				max_sim = double(sum) / k_num;
				similiar = i;
			}
		}
	}
	if (identical_flag == 0) {
		if (cur_elite_num < elite_num) {
			Copy_Solu_to_Elite(cur_elite_num);
			for (int i = 0; i < category_num; i++) {
				for (int j = 0; j < selnum[i]; j++) {
					int ver = vertex[i][j];
					elite_freq[i]++;
				}
			}
			cur_elite_num++;
			if (cur_elite_num == elite_num) {
				sort(elite, elite + elite_num, compareElite);//排序
			}
		}
		else {
			//replace the worst
			if (obj > elite[cur_elite_num - 1].obj) {
				for (int i = 0; i < category_num; i++) {
					for (int j = 0; j < selnum[i]; j++) {
						int ver = vertex[i][j];
						elite_freq[i]++;
					}
				}
				for (int i = 0; i < category_num; i++) {
					for (int j = 0; j < elite[cur_elite_num - 1].selnum[i]; j++) {
						int ver = elite[cur_elite_num - 1].vertex[i][j];
						elite_freq[i]--;
					}
				}
				Copy_Solu_to_Elite(cur_elite_num - 1);
				sort(elite, elite + elite_num, compareElite);//排序
			}
		}
	}
	else if (identical_flag == 2) {
		if (elite[similiar].obj < obj) {
			//replace the similar
			for (int i = 0; i < category_num; i++) {
				for (int j = 0; j < selnum[i]; j++) {
					int ver = vertex[i][j];
					elite_freq[i]++;
				}
			}
			for (int i = 0; i < category_num; i++) {
				for (int j = 0; j < elite[similiar].selnum[i]; j++) {
					int ver = elite[similiar].vertex[i][j];
					elite_freq[i]--;
				}
			}
			Copy_Solu_to_Elite(similiar);
			sort(elite, elite + elite_num, compareElite);//排序
		}
	}
}

void Elite_Update_imp() {
	//检测有没有一样的解
	int identical_flag = 0;//没有一样解
	int similiar = -1;
	int same_obj = -1;
	double max_sim = 0;
	for (int i = 0; i < cur_elite_num; i++) {
		int sum = 0;
		for (int j = 0; j < category_num; j++) {
			for (int m = 0; m < selnum[j]; m++) {
				int ver = vertex[j][m];
				if (elite[i].solu[ver] == 1) { sum++; }
			}
		}
		if (areAlmostEqual(obj, elite[i].obj)) { identical_flag = 1; same_obj = i; break; }
		else if (double(sum) / k_num >= max_simi_para) { identical_flag = 2; }
		if (max_sim < double(sum) / k_num) {
			max_sim = double(sum) / k_num;
			similiar = i;
		}
	}
	if (identical_flag == 0) {
		if (cur_elite_num < elite_num) {
			Copy_Solu_to_Elite(cur_elite_num);
			for (int i = 0; i < ver_num; i++) {
				elite_freq[i] += solu[i];
			}
			cur_elite_num++;
			if (cur_elite_num == elite_num) {
				sort(elite, elite + cur_elite_num, compareElite);//排序
			}
		}
		else {
			//replace the worst
			if (obj > elite[cur_elite_num - 1].obj && max_sim < max_simi_para) {
				for (int i = 0; i < ver_num; i++) {
					elite_freq[i] -= elite[cur_elite_num - 1].solu[i];
					elite_freq[i] += solu[i];
				}
				Copy_Solu_to_Elite(cur_elite_num - 1); //cout << "update worst" << endl;
				sort(elite, elite + elite_num, compareElite);//排序	
			}
		}
	}
	else if (identical_flag == 1) {
		double p = rand() % 100; p /= 100;
		if (p <= 0.5 && max_sim < max_simi_para) {
			for (int i = 0; i < ver_num; i++) {
				elite_freq[i] -= elite[same_obj].solu[i];
				elite_freq[i] += solu[i];
			}
			Copy_Solu_to_Elite(same_obj); //cout << "update sameobj" << endl;
			sort(elite, elite + elite_num, compareElite);//排序
		}
	}
	else if (identical_flag == 2) {
		if (obj > elite[similiar].obj) {
			//replace the similar
			for (int i = 0; i < ver_num; i++) {
				elite_freq[i] -= elite[similiar].solu[i];
				elite_freq[i] += solu[i];
			}
			Copy_Solu_to_Elite(similiar); //cout << "update similiar" << endl;
			sort(elite, elite + elite_num, compareElite);//排序
		}
	}
	/*for (int i = 0; i < cur_elite_num; i++) {
		cout << elite[i].obj << ", ";
	}
	cout << endl; system("pause");*/
}

//解的更新
void Solu_Update_P(int inver, int outver, bool* solu, double* mind, int** vertex, int* address, int* selnum, double& obj) {
	solu[inver] = 1; solu[outver] = 0;
	int incat = category[inver];//确定移进来的点的组别
	int inadr = address[inver]; //记录移进来点的address
	int outcat = category[outver];//确定移出去的点的组别
	int outadr = address[outver]; //记录移出去点的address
	if (incat == outcat) {
		vertex[incat][inadr] = outver;
		address[outver] = inadr;
		vertex[outcat][outadr] = inver;
		address[inver] = outadr;
	}
	else {
		int adr = selnum[incat];
		int ver = vertex[incat][adr];
		vertex[incat][inadr] = ver; address[ver] = inadr;
		vertex[incat][adr] = inver; address[inver] = adr;
		selnum[incat]++;
		selnum[outcat]--;
		adr = selnum[outcat];
		ver = vertex[outcat][adr];
		vertex[outcat][outadr] = ver; address[ver] = outadr;
		vertex[outcat][adr] = outver; address[outver] = adr;
	}
	//更新mind和目标值
	obj = double_max;
	for (int i = 0; i < ver_num; i++) {
		if (i == outver) {
			if (weight[inver][i] < mind[i]) {
				mind[i] = weight[inver][outver];
				antv_num[i] = 0;
				antv_mind[i][antv_num[i]] = inver;
				antv_num[i]++;
			}
			else if (areAlmostEqual(weight[inver][i], mind[i])) {
				antv_mind[i][antv_num[i]] = inver;
				antv_num[i]++;
			}
		}
		else if (i == inver) {
			int flag = -1;//如果outver跟inver的weight等于mind[inver]，flag= 1
			int posi = -1;
			for (int j = 0; j < antv_num[i]; j++) {
				if (outver == antv_mind[i][j]) { flag = 1; posi = j; break; }
			}
			if (flag == 1) {
				if (antv_num[i] > 1) {//mind不变，antv得更新
					antv_mind[i][posi] = antv_mind[i][antv_num[i] - 1];
					antv_num[i]--;
				}
				else {
					mind[i] = double_max;//更新mind[inver]找与不包含outver的解中最近的点集
					for (int j = 0; j < category_num; j++) {
						for (int m = 0; m < selnum[j]; m++) {
							int ver = vertex[j][m];
							if (ver != inver) {
								if (weight[i][ver] < mind[i]) {
									mind[i] = weight[i][ver];
									antv_num[i] = 0; antv_mind[i][antv_num[i]] = ver;
									antv_num[i]++;
								}
								else if (areAlmostEqual(weight[i][ver], mind[i])) {//fabs(weight[i][ver] - mind[i]<= 1e-6
									antv_mind[i][antv_num[i]] = ver;
									antv_num[i]++;
								}
							}
						}
					}
				}
			}
		}
		else {
			if (areAlmostEqual(weight[i][outver], mind[i]) && areAlmostEqual(weight[i][inver], mind[i])) {
				for (int j = 0; j < antv_num[i]; j++) {
					if (antv_mind[i][j] == outver) { antv_mind[i][j] = inver; }
				}
			}
			else if (weight[i][inver] < mind[i]) {
				mind[i] = weight[i][inver];
				antv_num[i] = 0;
				antv_mind[i][antv_num[i]] = inver;
				antv_num[i]++;
			}
			else if (areAlmostEqual(weight[i][inver], mind[i]) && weight[i][outver] > mind[i]) {
				antv_mind[i][antv_num[i]] = inver;
				antv_num[i]++;
			}
			else if (areAlmostEqual(weight[i][outver], mind[i]) && weight[i][inver] > mind[i]) {
				if (antv_num[i] > 1) {
					for (int j = 0; j < antv_num[i]; j++) {
						if (outver == antv_mind[i][j]) {
							antv_mind[i][j] = antv_mind[i][antv_num[i] - 1];
							antv_num[i]--;
							break;
						}
					}
				}
				else {
					mind[i] = double_max;
					for (int j = 0; j < category_num; j++) {
						for (int m = 0; m < selnum[j]; m++) {
							int ver = vertex[j][m];
							if (ver != i) {
								if (weight[i][ver] < mind[i]) {
									mind[i] = weight[i][ver];
									antv_num[i] = 0; antv_mind[i][antv_num[i]] = ver;
									antv_num[i]++;
								}
								else if (areAlmostEqual(weight[i][ver], mind[i])) {
									antv_mind[i][antv_num[i]] = ver;
									antv_num[i]++;
								}
							}
						}
					}
				}
			}
		}
		//更新目标值
		if (solu[i] == 1 && obj > mind[i]) {
			obj = mind[i];
			mind_e_obj_num = 0;
			mind_e_obj_ver[mind_e_obj_num] = i;
			mind_e_obj_num++;
		}
		else if (areAlmostEqual(obj, mind[i]) && solu[i] == 1) {//fabs(obj - mind[i]) < 1e-6
			mind_e_obj_ver[mind_e_obj_num] = i;
			mind_e_obj_num++;
		}
	}
}
void Solu_Update(int inver, int outver, bool* solu, double* mind, int** vertex, int* address, int* selnum, double& obj) {
	if (outver == -2) {//initialize_add，把选上的点移到前面k_i位来
		solu[inver] = 1;
		int incat = category[inver];//确定移进来的点的组别
		int inadr = address[inver]; //记录移进来点的address
		int outadr = selnum[incat];//确定移出点的adress
		outver = vertex[incat][outadr];//确定移出点的id
		vertex[incat][inadr] = outver;//更新移入点原位置上的点
		address[outver] = inadr;
		vertex[incat][outadr] = inver;//更新移出点原位置上的点
		address[inver] = outadr;
		selnum[incat]++;//更新这个组目前一共选了多少个点
		if (mind[inver] < obj) { //更新目标值
			obj = mind[inver];
			mind_e_obj_num = 0;
			mind_e_obj_ver[mind_e_obj_num] = inver;
			mind_e_obj_num++;
		}
		else if (areAlmostEqual(mind[inver], obj)) {
			//else if (fabs(mind[inver] - obj) <= 1e-6) {
			mind_e_obj_ver[mind_e_obj_num] = inver;
			mind_e_obj_num++;
		}
		max_mind1 = 0 - double_max; max_mind2 = 0 - double_max; max_mind = 0 - double_max;
		for (int i = 0; i < category_num; i++) {
			cmax_mind[i] = 0 - double_max;
		}
		for (int i = 0; i < ver_num; i++) {//更新各个点到所选点集之间的最短距离
			if (inver != i) {
				if (weight[i][inver] < mind[i]) {
					mind[i] = weight[i][inver];
					antv_num[i] = 0;
					antv_mind[i][antv_num[i]] = inver;
					antv_num[i]++;
					if (areAlmostEqual(mind[i], obj)) {//fabs(mind[i] - obj) <= 1e-6
						mind_e_obj_ver[mind_e_obj_num] = i;
						mind_e_obj_num++;
					}
				}
				else if (areAlmostEqual(weight[i][inver], mind[i])) {//fabs(weight[i][inver] - mind[i]) <= 1e-6
					antv_mind[i][antv_num[i]] = inver;
					antv_num[i]++;
				}
				int cat = category[i];
				if (solu[i] == 0 && mind[i] > max_mind) { max_mind = mind[i]; }
				if (solu[i] == 0 && mind[i] > max_mind1 && selnum[cat] < lower_k[cat]) { max_mind1 = mind[i]; }
				if (solu[i] == 0 && mind[i] > max_mind2 && selnum[cat] < upper_k[cat]) { max_mind2 = mind[i]; }
				for (int j = 0; j < category_num; j++) {
					if (solu[i] == 0 && cat == j && mind[i] > cmax_mind[j]) { cmax_mind[j] = mind[i]; }
				}
			}
		}
		//cout << "max_mind = " << max_mind << ", max_mind1 = " << max_mind1 << ", max_mind2 = " << max_mind2 << endl;
	}
	else if (inver == -2) {//delete

	}
	else if (inver != -2 && outver != -2) {//swap local search
		Snum[outver][inver]++; Snum[inver][outver]++;
		flip_freq[inver]++; flip_freq[outver]++;
		if (max_flip_freq < flip_freq[inver]) { max_flip_freq = flip_freq[inver]; }
		if (max_flip_freq < flip_freq[outver]) { max_flip_freq = flip_freq[outver]; }
		double rf = tabup1 + (rand() % tabup2) * 0.1;
		H[inver][outver] = iter + round(rf * tenure);
		H[outver][inver] = iter + round(rf * tenure);
		iter++;
		solu[inver] = 1; solu[outver] = 0;
		int incat = category[inver];//确定移进来的点的组别
		int inadr = address[inver]; //记录移进来点的address
		int outcat = category[outver];//确定移出去的点的组别
		int outadr = address[outver]; //记录移出去点的address
		if (incat == outcat) {
			vertex[incat][inadr] = outver;
			address[outver] = inadr;
			vertex[outcat][outadr] = inver;
			address[inver] = outadr;
		}
		else {
			int adr = selnum[incat];
			int ver = vertex[incat][adr];
			vertex[incat][inadr] = ver; address[ver] = inadr;
			vertex[incat][adr] = inver; address[inver] = adr;
			selnum[incat]++;
			selnum[outcat]--;
			adr = selnum[outcat];
			ver = vertex[outcat][adr];
			vertex[outcat][outadr] = ver; address[ver] = outadr;
			vertex[outcat][adr] = outver; address[outver] = adr;
		}
		//更新mind和目标值
		obj = double_max;
		for (int i = 0; i < ver_num; i++) {
			if (i == outver) {
				if (weight[inver][i] < mind[i]) {
					mind[i] = weight[inver][outver];
					antv_num[i] = 0;
					antv_mind[i][antv_num[i]] = inver;
					antv_num[i]++;
				}
				else if (areAlmostEqual(weight[inver][i], mind[i])) {
					antv_mind[i][antv_num[i]] = inver;
					antv_num[i]++;
				}
			}
			else if (i == inver) {
				int flag = -1;//如果outver跟inver的weight等于mind[inver]，flag= 1
				int posi = -1;
				for (int j = 0; j < antv_num[i]; j++) {
					if (outver == antv_mind[i][j]) { flag = 1; posi = j; break; }
				}
				if (flag == 1) {
					if (antv_num[i] > 1) {//mind不变，antv得更新
						antv_mind[i][posi] = antv_mind[i][antv_num[i] - 1];
						antv_num[i]--;
					}
					else {
						mind[i] = double_max;//更新mind[inver]找与不包含outver的解中最近的点集
						for (int j = 0; j < category_num; j++) {
							for (int m = 0; m < selnum[j]; m++) {
								int ver = vertex[j][m];
								if (ver != inver) {
									if (weight[i][ver] < mind[i]) {
										mind[i] = weight[i][ver];
										antv_num[i] = 0; antv_mind[i][antv_num[i]] = ver;
										antv_num[i]++;
									}
									else if (areAlmostEqual(weight[i][ver], mind[i])) {//fabs(weight[i][ver] - mind[i]<= 1e-6
										antv_mind[i][antv_num[i]] = ver;
										antv_num[i]++;
									}
								}
							}
						}
					}
				}
			}
			else {
				if (areAlmostEqual(weight[i][outver], mind[i]) && areAlmostEqual(weight[i][inver], mind[i])) {
					for (int j = 0; j < antv_num[i]; j++) {
						if (antv_mind[i][j] == outver) { antv_mind[i][j] = inver; }
					}
				}
				else if (weight[i][inver] < mind[i]) {
					mind[i] = weight[i][inver];
					antv_num[i] = 0;
					antv_mind[i][antv_num[i]] = inver;
					antv_num[i]++;
				}
				else if (areAlmostEqual(weight[i][inver], mind[i]) && weight[i][outver] > mind[i]) {
					antv_mind[i][antv_num[i]] = inver;
					antv_num[i]++;
				}
				else if (areAlmostEqual(weight[i][outver], mind[i]) && weight[i][inver] > mind[i]) {
					if (antv_num[i] > 1) {
						for (int j = 0; j < antv_num[i]; j++) {
							if (outver == antv_mind[i][j]) {
								antv_mind[i][j] = antv_mind[i][antv_num[i] - 1];
								antv_num[i]--;
								break;
							}
						}
					}
					else {
						mind[i] = double_max;
						for (int j = 0; j < category_num; j++) {
							for (int m = 0; m < selnum[j]; m++) {
								int ver = vertex[j][m];
								if (ver != i) {
									if (weight[i][ver] < mind[i]) {
										mind[i] = weight[i][ver];
										antv_num[i] = 0; antv_mind[i][antv_num[i]] = ver;
										antv_num[i]++;
									}
									else if (areAlmostEqual(weight[i][ver], mind[i])) {
										antv_mind[i][antv_num[i]] = ver;
										antv_num[i]++;
									}
								}
							}
						}
					}
				}
			}
			//更新目标值
			if (solu[i] == 1 && obj > mind[i]) {
				obj = mind[i];
				mind_e_obj_num = 0;
				mind_e_obj_ver[mind_e_obj_num] = i;
				mind_e_obj_num++;
			}
			else if (areAlmostEqual(obj, mind[i]) && solu[i] == 1) {//fabs(obj - mind[i]) < 1e-6
				mind_e_obj_ver[mind_e_obj_num] = i;
				mind_e_obj_num++;
			}
		}
	}
}

//检查解是否可行：k值，k_i值，obj值，vertex更新
void Check_Feasibility(bool* solu, int** vertex, int* selnum, double obj, double* mind) {
	int test_k = 0; double test_obj = double_max;
	for (int i = 0; i < ver_num; i++) {
		if (solu[i] == 1) {
			test_k++;
			for (int j = 0; j < ver_num; j++) {
				if (solu[j] == 1 && j != i) {
					if (weight[i][j] < test_obj) { test_obj = weight[i][j]; }
				}
			}
		}
	}
	if (test_k != k_num) {
		cout << "k error: solu_k = " << test_k << ", k_num = " << k_num << endl;
		system("pause");
	}
	if (obj != test_obj) { //fabs(obj - test_obj) > 1e-6
		cout << "obj error: solu_obj = " << obj << ", obj = " << test_obj << endl;
		system("pause");
	}
	for (int i = 0; i < category_num; i++) {
		//cout << "selnum[" << i << "] = " << selnum[i] << endl;
		if (selnum[i] > upper_k[i] || selnum[i] < lower_k[i]) {
			cout << "error: k[" << i << "] is " << selnum[i] << ", not in [" << lower_k[i] << "," << upper_k[i] << "]" << endl;
			system("pause");// exit(0);
		}
	}
	//检查mind
	for (int i = 0; i < ver_num; i++) {
		double test_mind = double_max;
		for (int j = 0; j < ver_num; j++) {
			if (j != i && solu[j] == 1) {
				if (test_mind > weight[i][j]) { test_mind = weight[i][j]; }
			}
		}
		if (mind[i] != test_mind) {
			cout << "error: solu_mind[" << i << "] = " << mind[i] << ", mind = " << test_mind << endl;
			system("pause");
		}
	}
}

//更新最优解
void Save_Best_Solu() {
	finishing_time = (double)clock();
	best_obj_fea = obj;
	cout << "best_obj = " << best_obj_fea << ", time = " << (finishing_time - starting_time) / CLOCKS_PER_SEC << endl;
	best_mind_e_obj_num = mind_e_obj_num;
	for (int i = 0; i < ver_num; i++) {
		best_solu[i] = solu[i];
		best_mind[i] = mind[i];
	}
	for (int i = 0; i < category_num; i++) {
		best_selnum[i] = selnum[i];
	}
	for (int i = 0; i < category_num; i++) {
		for (int j = 0; j < setsize[i]; j++) {
			best_vertex[i][j] = vertex[i][j];
			best_address[vertex[i][j]] = address[vertex[i][j]];
		}
	}
}

//初始解，max_mind
void Greedy_Random_Construction2(bool* solu, double* mind, int** vertex, int* address, int* selnum, double& obj) {
	for (int j = 0; j < sum_lower_k; j++) {
		RCL1_num = 0;
		for (int i = 0; i < category_num; i++) {
			if (selnum[i] < lower_k[i]) {
				for (int m = selnum[i]; m < setsize[i]; m++) {
					if (mind[vertex[i][m]] >= alpha * max_mind1) {
						RCL1[RCL1_num] = vertex[i][m]; RCL1_num++;
					}
				}
			}
		}
		int id = rand() % RCL1_num;
		Solu_Update(RCL1[id], -2, solu, mind, vertex, address, selnum, obj);
	}
	for (int j = sum_lower_k; j < k_num; j++) {
		RCL1_num = 0;
		for (int i = 0; i < category_num; i++) {
			if (selnum[i] < upper_k[i]) {
				for (int m = selnum[i]; m < setsize[i]; m++) {
					if (mind[vertex[i][m]] >= alpha * max_mind2) {
						RCL1[RCL1_num] = vertex[i][m]; RCL1_num++;
					}
				}
			}
		}
		int id = rand() % RCL1_num;
		Solu_Update(RCL1[id], -2, solu, mind, vertex, address, selnum, obj);
	}
	cout << "initial_obj = " << obj << endl;
	//Check_Feasibility(solu, vertex, selnum, obj, mind);
}

//创建swap需要的数组
void Build_Array_Swap() {
	int num = k_num * (ver_num - k_num);
	x = new int[num]; y = new int[num];
	H = new int* [ver_num];
	for (int i = 0; i < ver_num; i++) {
		H[i] = new int[ver_num];
	}
	dinfo = new DiffInfo[num];
	Snum = new int* [ver_num];
	for (int i = 0; i < ver_num; i++) {
		Snum[i] = new int[ver_num];
	}
	overnum = new int[category_num];
	lacknum = new int[category_num];
}

//初始化swap所需数组的数据
void Set_Initial_Value_Swap() {
	int num = k_num * (ver_num - k_num);
	for (int i = 0; i < num; i++) {
		x[i] = -1; y[i] = -1;
	}
	x_num = 0; y_num = 0;
	iter = 1;
	tenure = max_tabu_iter;// max(k_num, max_tabu_iter);
	for (int i = 0; i < ver_num; i++) {
		for (int j = 0; j < ver_num; j++) {
			H[i][j] = 0;
		}
	}
	for (int i = 0; i < num; i++) {
		dinfo[i].in = -1;
		dinfo[i].out = -1;
		dinfo[i].diff = 0.0;
	}
	for (int i = 0; i < ver_num; i++) {
		for (int j = 0; j < ver_num; j++) {
			Snum[i][j] = 0;
		}
	}
	for (int i = 0; i < category_num; i++) {
		overnum[i] = 0;
		lacknum[i] = 0;
	}
}

//初始化swap所需数组的数据
void Set_Initial_Value_Swap_notall() {
	iter = 1;
	for (int i = 0; i < ver_num; i++) {
		for (int j = 0; j < ver_num; j++) {
			H[i][j] = 0; Snum[i][j] = 0;
		}
	}
}

//计算删掉一个元素的新目标值
double Obj_delete_one(bool* solu, int outver) {
	double newobj = double_max;
	for (int i = 0; i < category_num; i++) {
		for (int j = 0; j < selnum[i]; j++) {
			for (int m = 0; m < category_num; m++) {
				for (int n = 0; n < selnum[m]; n++) {
					if (vertex[i][j] != outver && vertex[m][n] != outver && vertex[i][j] != vertex[m][n]) {
						if (newobj > weight[vertex[i][j]][vertex[m][n]]) {
							newobj = weight[vertex[i][j]][vertex[m][n]];
						}
					}
				}
			}

		}
	}
	return newobj;
}

//计算删掉一个元素inver的mind
double Mind_delete_one(bool* solu, int* antv_num, int** antv_mind, int inver, int outver) {
	double min = double_max;
	for (int n = 0; n < antv_num[inver]; n++) {
		if (outver == antv_mind[inver][n] && antv_num[inver] == 1) {
			for (int p = 0; p < ver_num; p++) {
				if (solu[p] == 1 && p != outver) {
					if (min > weight[inver][p]) {
						min = weight[inver][p];
					}
				}
			}
			break;
		}
	}
	return min;
}

double p1 = 0.8, p2 = 0.9, p3 = 1.0;
void Swap_Local_Search_ProbTabu_cdap(int timelimit) {
	x_num = 0;
	double newobj;
	int inver = -1, outver = -1;
	//对于每一个mind=obj的已选点来说计算可以跟它进行swap的点中潜在move gain最大的
	for (int i = 0; i < mind_e_obj_num; i++) {
		outver = mind_e_obj_ver[i];
		newobj = Obj_delete_one(solu, outver);
		int outcat = category[outver];
		for (int j = 0; j < category_num; j++) {
			for (int m = selnum[j]; m < setsize[j]; m++) {
				inver = vertex[j][m];
				if (iter >= H[inver][outver]) {
					if (selnum[outcat] > lower_k[outcat] - ita_para1) {
						if ((selnum[j] < upper_k[j] + ita_para2 && j != outcat) || (j == outcat)) {
							double improve;
							double min = Mind_delete_one(solu, antv_num, antv_mind, inver, outver);
							if (min != double_max) { improve = min - mind[outver]; }
							else { improve = mind[inver] - mind[outver]; }
							if (improve < 0) { improve -= Snum[inver][outver]; }
							dinfo[x_num].in = inver; dinfo[x_num].out = outver; dinfo[x_num].diff = improve;
							x_num++;
						}
					}
					else {
						if (j == outcat) {
							double improve;
							double min = Mind_delete_one(solu, antv_num, antv_mind, inver, outver);
							if (min != double_max) { improve = min - mind[outver]; }
							else { improve = mind[inver] - mind[outver]; }
							if (improve < 0) { improve -= Snum[inver][outver]; }
							dinfo[x_num].in = inver; dinfo[x_num].out = outver; dinfo[x_num].diff = improve;
							x_num++;
						}
					}
				}
				else {
					if (selnum[outcat] > lower_k[outcat] - ita_para1) {
						if ((selnum[j] < upper_k[j] + ita_para2 && j != outcat) || (j == outcat)) {
							double improve;
							double min = Mind_delete_one(solu, antv_num, antv_mind, inver, outver);
							if (areAlmostEqual(min, double_max)) { min = mind[inver]; }
							double mobj = std::min(min, newobj);
							if (mobj > best_obj_all) {//_thisroundbest_obj
								improve = min - mind[outver];
								if (improve < 0) { improve -= Snum[inver][outver]; }
								dinfo[x_num].in = inver; dinfo[x_num].out = outver; dinfo[x_num].diff = improve;
								x_num++;
							}
						}
					}
					else {
						if (j == outcat) {
							double improve;
							double min = Mind_delete_one(solu, antv_num, antv_mind, inver, outver);
							if (areAlmostEqual(min, double_max)) { min = mind[inver]; }
							double mobj = std::min(min, newobj);
							if (mobj > best_obj_all) {//_thisroundbest_obj
								improve = min - mind[outver];
								if (improve < 0) { improve -= Snum[inver][outver]; }
								dinfo[x_num].in = inver; dinfo[x_num].out = outver; dinfo[x_num].diff = improve;
								x_num++;
							}
						}
					}
				}
			}
		}
	}
	if (x_num != 0) {
		//cout << x_num << endl;
		double p = rand() % 100; p /= 100;
		std::sort(dinfo, dinfo + x_num, [](const DiffInfo& a, const DiffInfo& b) { return a.diff > b.diff; });
		int id;
		int b = round(0.1 * x_num);
		if (p <= p1) { id = 0; }
		else if (p <= p2) {
			if (b > 0) { id = rand() % b; }
			else { id = 0; }
		}
		else { id = rand() % x_num; }
		Solu_Update(dinfo[id].in, dinfo[id].out, solu, mind, vertex, address, selnum, obj);
	}
}

void Repair_Swap() {
	//对每个小组，确定lacknum和overnum，把over的换成一个lack的
	int outver = -1, inver = -1;
	int sumover = 0; int sumlack = 0;
	for (int i = 0; i < category_num; i++) {
		lacknum[i] = std::max(0, lower_k[i] - selnum[i]);
		overnum[i] = std::max(0, selnum[i] - upper_k[i]);
		sumover += overnum[i];
		sumlack += lacknum[i];
	}
	while (sumlack != 0 || sumover != 0) {
		x_num = 0; double max_improve = 0 - double_max;
		if (sumlack != 0) {
			for (int i = 0; i < category_num; i++) {
				if (selnum[i] < lower_k[i]) {
					for (int j = selnum[i]; j < setsize[i]; j++) {
						inver = vertex[i][j];
						for (int m = 0; m < category_num; m++) {
							if (selnum[m] > lower_k[m]) {
								for (int n = 0; n < selnum[m]; n++) {
									outver = vertex[m][n];
									double min = Mind_delete_one(solu, antv_num, antv_mind, inver, outver);
									double improve;
									if (min != double_max) { improve = min; }
									else { improve = mind[inver]; }
									if (max_improve < improve) {
										max_improve = improve; x_num = 0;
										x[x_num] = outver; y[x_num] = inver; x_num++;
									}
									else if (areAlmostEqual(improve, max_improve)) {
										x[x_num] = outver; y[x_num] = inver; x_num++;
									}
								}
							}
						}
					}
				}
			}
		}
		if (sumover != 0) {
			for (int i = 0; i < category_num; i++) {
				if (selnum[i] > upper_k[i]) {
					for (int j = 0; j < selnum[i]; j++) {
						outver = vertex[i][j];
						for (int m = 0; m < category_num; m++) {
							if (selnum[m] < upper_k[m]) {
								for (int n = selnum[m]; n < setsize[m]; n++) {
									inver = vertex[m][n];
									double min = Mind_delete_one(solu, antv_num, antv_mind, inver, outver);
									double improve;
									if (min != double_max) { improve = min; }
									else { improve = mind[inver]; }
									if (max_improve < improve) {
										max_improve = improve; x_num = 0;
										x[x_num] = outver; y[x_num] = inver; x_num++;
									}
									else if (areAlmostEqual(improve, max_improve)) {
										x[x_num] = outver; y[x_num] = inver; x_num++;
									}
								}
							}
						}
					}
				}
			}
		}
		if (x_num != 0) {
			int id = rand() % x_num;
			Solu_Update(y[id], x[id], solu, mind, vertex, address, selnum, obj);
			Elite_Update_imp();
			if (obj > best_this_all) { best_this_all = obj; Copy_Solu_to_Elite(elite_num); }
			if (obj > best_obj_all) { best_obj_all = obj; }
			sumover = 0; sumlack = 0;
			for (int i = 0; i < category_num; i++) {
				lacknum[i] = std::max(0, lower_k[i] - selnum[i]);
				overnum[i] = std::max(0, selnum[i] - upper_k[i]);
				sumover += overnum[i];
				sumlack += lacknum[i];
			}
		}
	}
	if ((obj > best_obj_fea) || (areAlmostEqual(obj, best_obj_fea) && best_mind_e_obj_num > mind_e_obj_num)) {
		Save_Best_Solu();
	}
}

//probabilistic tabu search(cdap)
double fea_para = 0.5;//连续多少轮在不可行解中，就返回一次可行
int ita_para = 3;//每组上下界参数
void PTS_LOW(int timelimit) {
	int iter_non_improve = 0;
	int iter_non_feasible = 0;
	int iter_feasible = 0;
	best_this_all = obj;
	int cur_k = 0, flag = 1;
	do {//swap(i,j)：i是要移出的点，j是要移入的点
		if (iter_non_feasible >= round(fea_para * k_num)) {
			iter_non_feasible = 0;
			Repair_Swap();
		}
		Swap_Local_Search_ProbTabu_cdap(timelimit);
		//判断解是否可行
		cur_k = 0, flag = 1;
		for (int i = 0; i < category_num; i++) {
			cur_k += selnum[i];
			if (selnum[i] <= upper_k[i] && selnum[i] >= lower_k[i]) { flag = 1; }
			else { flag = 0; break; }
		}
		if (cur_k == k_num && flag == 1) {
			iter_feasible++; iter_non_feasible = 0;
			if ((obj > best_obj_fea) || (areAlmostEqual(obj, best_obj_fea) && best_mind_e_obj_num > mind_e_obj_num)) {
				Save_Best_Solu();
			}
		}
		else { iter_non_feasible++; }
		//判断这个解是否更新了本轮最优
		Elite_Update_imp();
		if (obj > best_obj_all) { best_obj_all = obj; }
		//判断这个解是否更新了全局最优
		if (obj > best_this_all) {
			best_this_all = obj; iter_non_improve = 0; Copy_Solu_to_Elite(elite_num);
			if (cur_k == k_num && flag == 1) {}
			else {
				//Copy_Solu_to_Elite(elite_num + 1);
				Repair_Swap();
				//Copy_Elite_to_Solu(elite_num + 1);
			}
		}
		else { iter_non_improve++; }
		if (((double)clock() - starting_time) / CLOCKS_PER_SEC > timelimit) { break; }
	} while (iter_non_improve < max_non_imp_iter);//300
	//cout << back_to_fea << endl; system("pause");
}

double elite_para = 0.2;//0.2
double jump_mag = 0.1;//0.1
void Perturb() {
	for (int j = 0; j < ver_num; j++) {
		int i = elite_score[j].ver;
		elite_score[j].score = (elite_num - elite_freq[i]) * elite_freq[i];
		elite_score[j].score /= double(elite_num * elite_num);
		elite_score[j].score += elite_para * (1 - flip_freq[i] / max_flip_freq);
	}
	sort(elite_score, elite_score + ver_num, compareEliteScore);//排序
	int id = rand() % cur_elite_num;
	Copy_Elite_to_Solu(id); //Repair_Swap();
	//Copy_Elite_to_Solu(0);//change
	int inver = -1, outver = -1;
	int pcount = 0;
	for (int i = 0; i < ver_num; i++) {
		outver = elite_score[i].ver;
		int outcat = category[outver];
		if (solu[outver] == 1) {
			for (int j = 0; j < ver_num; j++) {
				inver = elite_score[j].ver;
				int incat = category[inver];
				if (i != j && solu[inver] == 0) {
					if (selnum[outcat] > lower_k[outcat] - ita_para1) {
						if ((selnum[incat] < upper_k[incat] + ita_para2 && incat != outcat) || (incat == outcat)) {
							Solu_Update_P(inver, outver, solu, mind, vertex, address, selnum, obj);
							int flag = 1;
							for (int i = 0; i < category_num; i++) {
								if (selnum[i] <= upper_k[i] && selnum[i] >= lower_k[i]) { flag = 1; }
								else { flag = 0; break; }
							}
							if (flag == 1) {
								if ((obj > best_obj_fea) || (areAlmostEqual(obj, best_obj_fea) && best_mind_e_obj_num > mind_e_obj_num)) {
									Save_Best_Solu();
								}
							}
							Elite_Update_imp();
							if (obj > best_obj_all) { best_obj_all = obj; }
							//cout << outver << endl;
							pcount++;
							break;
						}
					}
					else {
						if (incat == outcat) {
							Solu_Update_P(inver, outver, solu, mind, vertex, address, selnum, obj);
							int flag = 1;
							for (int i = 0; i < category_num; i++) {
								if (selnum[i] <= upper_k[i] && selnum[i] >= lower_k[i]) { flag = 1; }
								else { flag = 0; break; }
							}
							if (flag == 1) {
								if ((obj > best_obj_fea) || (areAlmostEqual(obj, best_obj_fea) && best_mind_e_obj_num > mind_e_obj_num)) {
									Save_Best_Solu();
								}
							}
							Elite_Update_imp();
							if (obj > best_obj_all) { best_obj_all = obj; }
							//cout << outver << endl;
							pcount++;
							break;
						}
					}
				}
			}
		}
		if (pcount >= round(jump_mag * k_num)) { break; }//round(jump_mag * k_num)//jumpnum
	}
}

int main(int argc, char** argv) {
	int timelimit;
	int input_k;
	string ins_name = argv[1];
	string res_name = ins_name;
	sscanf(argv[2], "%d", &timelimit);
	sscanf(argv[3], "%d", &input_k);
	k_num = input_k;
	ins_name += ".csv";
	res_name += "_k";
	res_name += to_string(k_num);
	res_name += ".txt";
	string input_file = "Instance_paperfea/";
	string output_file = "NEWK/R_PTS_Perturb_SO/";//R_PTS_Perturb_SO//R_Grasp_SO
	input_file += ins_name;
	output_file += res_name;
	ofstream outsol(output_file, ios::app);
	if (!outsol) {
		cout << "can't open result file" << endl;
	}
	Build_Array_Ins(input_file);
	Read_File(input_file);
	Euclidean_Dist(weight);
	for (int i = 0; i < ver_num; i++) {
		delete[] cor[i];
	}
	delete[] cor;
	//if (ver_num < 1000) { timelimit = 30; }
	//else { timelimit = 60; }
	if (ver_num < 1000) { timelimit = 30; }
	else if (ver_num <= 10000) { timelimit = 60; }
	else { timelimit = 600; }
	Set_k_Each_Category();
	cout << "All the data is done, construct the initial solution..." << endl;
	//500 0.5 0.7 0.4 0.8 0.9 0.3 6 10 2 3 0.9
	//1000 0.7 0.2 0.2 0.8 0.9 0.4 1 10 2 3 0.1(best)
	//500 0.9 0.1 0.6 0.8 0.9 0.2 7 50 2 5 0.4
	//597 500 0.2 0.1 0.65 0.8 0.9 0.3 5 30 4 3 0.1
	max_non_imp_iter = 500;
	elite_para = 0.2;
	jump_mag = 0.1;
	max_simi_para = 0.65;
	tabup1 = 0.3; tabup2 = 5;
	max_tabu_iter = 30; elite_num = 4;
	ita_para = 3; fea_para = 0.1;
  ita_para1 = ceil(0.5 * (upper_k[0] + lower_k[0]) / ita_para);
	ita_para2 = ceil(0.5 * (upper_k[0] + lower_k[0]) / ita_para);
	if (ver_num > 40000) { 
		ita_para = 25; fea_para = 0.1; max_non_imp_iter = 1000;
		ita_para1 = round(0.5 * (upper_k[0] + lower_k[0]) / ita_para);
		ita_para2 = round(0.5 * (upper_k[0] + lower_k[0]) / ita_para);
	}
	Build_Array_Solu();
	Build_Array_Swap();
	Build_Array_Elite();
	for (int r = 0; r < 10; r++) {
		srand((unsigned)time(NULL));
		Set_Initial_Value();
		Set_Initial_Value_best();
		Set_Initial_Value_Swap();
		Set_Initial_Value_Elite();
		starting_time = (double)clock();
		cout << "******************************** Round ********************************" << endl;
		Greedy_Random_Construction2(solu, mind, vertex, address, selnum, obj);
		Save_Best_Solu();
		best_obj_all = obj; Elite_Update_imp();//delete
		while (((double)clock() - starting_time) / CLOCKS_PER_SEC < timelimit) {
			PTS_LOW(timelimit);
			Perturb();
			Set_Initial_Value_Swap_notall();
		}
		cout << "obj = " << best_obj_fea << ", time = " << (finishing_time - starting_time) / CLOCKS_PER_SEC << endl;
		outsol << "obj = " << best_obj_fea << ", time = " << (finishing_time - starting_time) / CLOCKS_PER_SEC << endl;
	}
	return 0;
}
