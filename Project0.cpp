#include<bits/stdc++.h>
using namespace std;
int answer;
int nianling, teshu, riqi, piao;
double beilv;
void chapiao() {
	int huifu;
	cout << "标准票：1，儿童票：2，老年票：3，残障票：4，婴幼儿：5，二日票：0"<<endl;
	cin >> huifu;
	cout << "常规日     高峰日    特别高峰日"<<endl;
	switch (huifu)
	{
	case 1:  cout << "475￥   599￥  799￥"<<endl;break;
	case 2: cout << "356￥   449￥  599￥" << endl; break;
	case 3: cout << "356￥   449￥  599￥" << endl; break;
	case 4: cout << "356￥   449￥  599￥" << endl; break;
	case 5: cout << "0￥     0￥    0￥" << endl; break;
	case 0: cout << "428￥   539￥  719￥" << endl; break;
	default:cout << "不合规范的输入 " << endl;
	}
}


//以下使用了一些ai辅助以构建完美的数学方法
bool isLeapYear(int year)
{
    if ((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0))
        return true;
    return false;
}

// 判断日期是否合法
bool isDateValid(int y, int m, int d)
{
    if (y < 1 || y > 9999)
        return false;
    if (m < 1 || m > 12)
        return false;

    int dayMax[] = { 31,28,31,30,31,30,31,31,30,31,30,31 };
    if (isLeapYear(y))
        dayMax[1] = 29;

    if (d < 1 || d > dayMax[m - 1])
        return false;
    return true;
}

// 蔡勒公式 返回 0~6：0=周日，1=周一，2=周二，3=周三，4=周四，5=周五，6=周六
int getWeek(int y, int m, int d)
{
    if (m == 1 || m == 2)
    {
        m += 12;
        y--;
    }
    int c = y / 100;
    int yy = y % 100;
    int w;
    w = (yy + yy / 4 + c / 4 + 13 * (m + 1) / 5 + d - 2 * c) % 7;
    if (w < 0) w += 7;
    w = w - 1;
    return w;
}

// 获取日期类型
const char* getDayType(int y, int m, int d, int weekNum)
{
    bool isNationalDay = (m == 10 && d >= 1 && d <= 7);
    bool isMayDay = (m == 5 && d >= 1 && d <= 5);
    riqi = 1;
    if (isNationalDay || isMayDay)
    {
        riqi = 3;
        return "特别高峰日";
    }
    if (weekNum == 0 || weekNum == 6)
    {
        riqi = 2;
        return "高峰日";
    }
    return "常规日";
}

// 从8位数字拆分出年、月、日
void splitDate(int num8, int& y, int& m, int& d)
{
    y = num8 / 10000;
    m = (num8 / 100) % 100;
    d = num8 % 100;
}

// 比较两个8位日期，返回 true 代表 dateA <= dateB
bool dateLessOrEqual(int dateA, int dateB)
{
    return dateA <= dateB;
}

// 计算周岁：birth 出生日期，today 当前日期；前提：两个日期合法，today >= birth
int calcAge(int birth, int today)
{
    int by, bm, bd;
    int ty, tm, td;
    splitDate(birth, by, bm, bd);
    splitDate(today, ty, tm, td);

    int age = ty - by;
    // 如果当前月日 < 出生月日，没过生日，年龄减一
    if ((tm < bm) || (tm == bm && td < bd))
    {
        age--;
    }
    return age;
}

void checkOneDate(int num8)
{
    int y, m, d;
    splitDate(num8, y, m, d);
    cout << y << "-" << m << "-" << d << "\t";
    if (!isDateValid(y, m, d))
    {
        cout << "日期不合法！" << endl;
        return;
    }
    int week = getWeek(y, m, d);
    const char* weekStr[] = { "星期日","星期一","星期二","星期三","星期四","星期五","星期六" };
    const char* dayType = getDayType(y, m, d, week);
    cout << weekStr[week] << "  " << dayType << endl;
}


int main() {
	cout << "=================票务系统==================" << endl;
	while (true) {
		cout << "请选择您的要求，按1进入查票，按2进入购票： " << endl;
		cin >> answer;
		if (answer == 1) {
			chapiao();
		}
		else if (answer == 2) {
            int birthInput, todayInput;
            cout << "请输入8位出生日期(YYYYMMDD)：";
            cin >> birthInput;
            cout << "请输入8位入院日期(YYYYMMDD)：";
            cin >> todayInput;
            cout << "特殊需求，残障票按1，购买2日票按2，否则选0："<<endl;
            cout << "注意：入园两日则必须只选择两日票，折扣不可叠加" << endl;
            cin >> teshu;

            // 校验输入是否为8位
            if (birthInput < 10000000 || birthInput>99999999 || todayInput < 10000000 || todayInput>99999999)
            {
                cout << "输入必须是8位数字！" << endl;
              
            }

            int by, bm, bd;
            int ty, tm, td;
            splitDate(birthInput, by, bm, bd);
            splitDate(todayInput, ty, tm, td);

            if (!isDateValid(by, bm, bd))
            {
                cout << "出生日期不合法！" << endl;
                return 0;
            }
            if (!isDateValid(ty, tm, td))
            {
                cout << "当前日期不合法！" << endl;
                return 0;
            }

            if (!dateLessOrEqual(birthInput, todayInput))
            {
                cout << "错误：当前日期不能早于出生日期！" << endl;
                return 0;
            }

            cout << "\n=================日期信息=================" << endl;
            cout << "当前日期：";
            checkOneDate(todayInput);
            

            int age = calcAge(birthInput, todayInput);
            cout << "\n周岁年龄：" << age << "岁" << endl;

            if (age >= 3 && age <= 11)
            {
                cout << "人员类型：儿童" << endl;
                nianling = 1;
            }
            else if (age > 60)
            {
                cout << "人员类型：老年" << endl;
                nianling = 2;
            }
            else if (age < 3) {
                cout << "人员类型：婴幼儿" << endl;
                nianling = 0;
            }
            else 
            {
                cout << "人员类型：普通" << endl;
                nianling = 3;
            }
            

            if (riqi == 1) {
                piao = 475;
            }
            else if (riqi == 2) {
                piao = 599;
            }
            else {
                piao = 799;
            }

            if (teshu == 2) {
                beilv = 0.9;
                cout << "购票类型：两日票";
            }
            else if (teshu == 1) {
                beilv = 0.75;
                cout << "购票类型：残障票";
            }
            else if (nianling == 0) {
                beilv = 0.0;
                cout << "购票类型：婴幼儿票";
            }
            
            else if (nianling == 1) {
                cout << "购票类型：儿童票";
                beilv = 0.75;
            }
            else if (nianling == 2) {
                cout << "购票类型：老年票";
                beilv = 0.75;
            }
            else {
                beilv = 1.0;
                cout << "购票类型：标准票";
            }
           

            cout << "最终票价：" <<fixed<<setprecision(0)<< piao * beilv<<endl;
            cout << "**************感谢您的使用****************" << endl;
		}

	}
}