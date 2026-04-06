/*
Skeleton code for External storage management
*/

#include <string>
#include <ios>
#include <fstream>
#include <vector>
#include <string>
#include <string.h>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <cmath>
#include "classes.h"
using namespace std;


int main(int argc, char* const argv[]) {

    // Initialize the Storage Manager Class with the Binary .dat file name we want to create
    StorageManager manager("EmployeeRelation.dat");

    // Assuming the Employee.CSV file is in the same directory, 
    // we want to read from the Employee.csv and write into the new data_file
    manager.createFromFile("Employee.csv");

    // TODO: You'll receive employee IDs as arguments, process them to retrieve the record, or display a message if not found. 
    // Iterate through command line input 
    if (argc > 1)
    {
        for (int i = 1; i < argc; i++)
            manager.findAndPrintEmployee(atoi(argv[i]));
        return 0;
    }

    // Prompt user if no command line input
    string input;
    int id;
    int quit = 0;
    while (!quit)
    {
        cout << "Enter employee ID number to search for, or \"quit\" to quit:\n";
        getline(cin, input);
        stringstream str_stream(input); // string stream to test int versus string

        // int
        if (str_stream >> id)
            manager.findAndPrintEmployee(id);
        // "quit"
        else if (input == "quit")
        {
            quit = 1;
            cout << "Have a nice day!" << endl;
        }
        // invalid
        else
            cout << "\"" << input << "\" is not a valid input, please try again." << endl;
    }
    return 0;
}
