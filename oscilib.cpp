/* OCILIB & C++ */
#include <iostream>
#include <iomanip>
#include <ocilib.hpp>
using namespace std;
using namespace ocilib;

int main()
{
	try
	{
		Environment::Initialize();
		Connection conn("xe", "bluejay", "bj_19_20");

		Statement stmt(conn);
		stmt.Execute("select to_number(round(sysdate - to_date('2000-01-01', 'YYYY-MM-DD'), 2)) from dual");
		Resultset rs = stmt.GetResultset();
		rs.Next();

		cout << fixed << setprecision(2) << rs.Get<double>(1) << '\n';

		conn.Close();
	}

	catch(exception &ex)
	{
		cout << ex.what() << '\n';
	}

	Environment::Cleanup();

	return EXIT_SUCCESS;
} // main()