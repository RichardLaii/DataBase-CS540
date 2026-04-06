#include <fstream>
#include <iostream>
#include <sstream>
#include <vector>
#include <unordered_map>
#include <cstring>
#include <cmath>

using namespace std;

class Record {
public:
    int id, manager_id; // Employee ID and their manager's ID
    string bio, name; // Fixed length string to store employee name and biography

    Record(vector<string> &fields) {
        id = stoi(fields[0]);
        name = fields[1];
        bio = fields[2];
        manager_id = stoi(fields[3]);
    }

    // Function to get the size of the record
    int get_size() {
        // sizeof(int) is for name/bio size() in serialize function
        // sizeof(int) * 6 for indices of where sections begin and records end
        return (sizeof(int) * 6) + sizeof(id) + sizeof(manager_id) + sizeof(int) + name.size() + sizeof(int) + bio.size();
    }

    // Take a look at Figure 9.9 and read the Section 9.7.2 [Record Organization for Variable Length Records]
    // TODO: Consider using a delimiter in the serialize function to separate these items for easier parsing.
    string serialize() const {
        ostringstream oss;
        int name_len = name.size();
        int bio_len = bio.size();
        // Indices for where entries start, and where record ends
        int id_start = sizeof(int) * 6;
        int mang_start = id_start + sizeof(id);
        int name_len_start = mang_start + sizeof(manager_id);
        int name_start = name_len_start + sizeof(int);
        int bio_len_start = name_start + name.size();
        int bio_start = bio_len_start + sizeof(int);
        //int record_end = bio_start + bio.size();
        // Indices
        oss.write(reinterpret_cast<const char*>(&id_start), sizeof(id_start)); // Writes the binary representation of the ID index
        oss.write(reinterpret_cast<const char*>(&mang_start), sizeof(mang_start)); // Writes the binary representation of the Manager id index
        oss.write(reinterpret_cast<const char*>(&name_len_start), sizeof(name_len_start)); // Writes the binary representation of the name len index
        oss.write(reinterpret_cast<const char*>(&name_start), sizeof(name_start)); // Writes the binary representation of the name index
        oss.write(reinterpret_cast<const char*>(&bio_len_start), sizeof(bio_len_start)); // Writes the binary representation of the bio len index
        oss.write(reinterpret_cast<const char*>(&bio_start), sizeof(bio_start)); // Writes the binary representation of the bio index
        //oss.write(reinterpret_cast<const char*>(&record_end), sizeof(record_end)); // Writes the binary representation of the record end index
        // Entries
        oss.write(reinterpret_cast<const char*>(&id), sizeof(id)); // Writes the binary representation of the ID.
        oss.write(reinterpret_cast<const char*>(&manager_id), sizeof(manager_id)); // Writes the binary representation of the Manager id
        oss.write(reinterpret_cast<const char*>(&name_len), sizeof(name_len)); // // Writes the size of the Name in binary format.
        oss.write(name.c_str(), name.size()); // writes the name in binary form
        oss.write(reinterpret_cast<const char*>(&bio_len), sizeof(bio_len)); // // Writes the size of the Bio in binary format.
        oss.write(bio.c_str(), bio.size()); // writes bio in binary form
        return oss.str();
    }

    static Record deserialize(string record_data) {
        vector<int> starts(6);
        int offset = 0;
        // Get locations of where each section starts from record
        for (int i = 0; i < 6; i++)
        {
            memcpy(&starts[i], record_data.c_str() + offset, sizeof(int));
            offset += sizeof(int);
        }

        // Read length of name and bio
        int name_len, bio_len;
        memcpy(&name_len, record_data.c_str() + starts[2], sizeof(int));
        memcpy(&bio_len, record_data.c_str() + starts[4], sizeof(int));

        // Read id, name, bio, manager_id into fields
        vector<string> fields;
        int id, manager_id;
        string name, bio;
        name.resize(name_len * sizeof(char));
        bio.resize(bio_len * sizeof(char));
        memcpy(&id, record_data.c_str() + starts[0], sizeof(int)); // Read id
        fields.push_back(to_string(id));
        memcpy(&name[0], record_data.c_str() + starts[3], name_len * sizeof(char)); // Read name
        fields.push_back(name);
        memcpy(&bio[0], record_data.c_str() + starts[5], bio_len * sizeof(char)); // Read bio
        fields.push_back(bio);
        memcpy(&manager_id, record_data.c_str() + starts[1], sizeof(int)); // Read manager id
        fields.push_back(to_string(manager_id));
        // Create and return record based on fields
        return Record(fields);
    }

    void print() {
        cout << "\tID: " << id << "\n";
        cout << "\tNAME: " << name << "\n";
        cout << "\tBIO: " << bio << "\n";
        cout << "\tMANAGER_ID: " << manager_id << "\n";
    }
};

class Page {
public:
    vector<Record> records; // Data_Area containing the records
    vector<pair<int, int>> slot_directory; // Slot directory containing offset and size of each record
    int cur_size = 2 * sizeof(int); // Current size of the page including the overflow page pointer. if you also write the length of slot directory change it accordingly.
    int rec_size = 0; // holds how much of the page is records
    int overflowPointerIndex;  // Initially set to -1, indicating the page has no overflow page. 
                               // Update it to the position of the overflow page when one is created.

    // Constructor
    Page() : overflowPointerIndex(-1) {}

    // Reset page to default state
    void clean_page() {
        cur_size = 2 * sizeof(int);
        rec_size = 0;
        overflowPointerIndex = -1;
        records.clear();
        slot_directory.clear();
    }

    // Function to pop a record from the page
    Record pop_record(int j) {
        if (j >= records.size()) {
            cerr << "Error: Index " << j << " not in record vector of size " << records.size() << endl;
            exit(1);
        }
        Record r = records[j];
        // Update page size counters
        int rSize = r.get_size();
        rec_size -= rSize;
        cur_size -= rSize + (sizeof(int) * 2); // rec size + slot size

        // Remove record information from vectors
        records.erase(records.begin() + j);
        slot_directory.erase(slot_directory.begin() + j);

        // Update slots to have correct offsets
        slot_directory[0].first = 0;
        for (int j = 1; j < slot_directory.size(); j++)
            slot_directory[j].first = slot_directory[j - 1].first + slot_directory[j - 1].second;
        return r;
    }

    // Function to insert a record into the page
    bool insert_record_into_page(Record r) {
        int record_size = r.get_size();
        int slot_size = sizeof(int) * 2;
        if (cur_size + record_size + slot_size > 4096) { //Check if page size limit exceeded, considering slot directory size
            return false; // Cannot insert the record into this page
        } else {
            records.push_back(r); // Record stored in current page

            // update slot directory information
            slot_directory.push_back({ rec_size, record_size }); // <record_offset, record_size>
            rec_size += record_size; // Updating how much of page is records
            cur_size += record_size + slot_size; // Updating total page size
            return true;
        }
    }

    // Function to write the page to a binary output stream. 
    void write_into_data_file(ostream &out) const {
        char page_data[4096] = {0}; // Buffer to hold page data
        int offset = 0;

        // Write records into page_data buffer
        for (const auto &record: records) {
            string serialized = record.serialize();
            memcpy(page_data + offset, serialized.c_str(), serialized.size());
            offset += serialized.size();
        }

        //  - Write overflowPointerIndex into page_data buffer.
        offset = 4096 - sizeof(int);
        memcpy(page_data + offset, &overflowPointerIndex, sizeof(int));

        // Store how many slots there are
        offset -= sizeof(int);
        int slot_count = slot_directory.size();
        memcpy(page_data + offset, &slot_count, sizeof(int));

        //  - Write slot_directory in reverse order into page_data buffer.
        //  You should write the first entry of the slot_directory, which have the info about the first record at the bottom of the page, before overflowPointerIndex.
        for (const auto& slots : slot_directory) { // TO_DO: Write the slot-directory information into page_data. You'll use slot-directory to retrieve record(s).
            // Writing record_size into page_data
            int record_size = slots.second;
            offset -= sizeof(record_size);
            memcpy(page_data + offset, reinterpret_cast<const char*>(&record_size), sizeof(record_size)); // Writing record_size into page_data

            // Writing record_offset into page_data
            int record_offset = slots.first;
            offset -= sizeof(record_offset);
            memcpy(page_data + offset, reinterpret_cast<const char*>(&record_offset), sizeof(record_offset)); // Writing record_offset into page_data
        }
        // Write the page_data buffer to the output stream
        out.write(page_data, sizeof(page_data));
    }

    // Function to read a page from a binary input stream
    bool read_from_data_file(istream &in) {
        if (in.peek() == EOF)
            return false;

        char page_data[4096] = {0}; // Buffer to hold page data
        in.read(page_data, 4096); // Read data from input stream
        streamsize bytes_read = in.gcount();
        if (bytes_read == 4096) {
            // Clean page before reading into it
            clean_page();

            // Get overflow Pointer Index and Slot Count
            memcpy(&overflowPointerIndex, page_data + 4096 - sizeof(int), sizeof(int));
            int slot_count = 0;
            memcpy(&slot_count, page_data + 4096 - (2 * sizeof(int)), sizeof(int));
            cur_size += slot_count * sizeof(int) * 2; // include slots in size

            // Get slots start and end (with start being at bottom of the page)
            int slot_dir_start = 4096 - (2 * sizeof(int)); // end of page, skip overflow pointer and slot count
            int slot_dir_end = slot_dir_start - (slot_count * sizeof(int) * 2); // slots are two ints

            // Read in slots
            for (int i = slot_dir_start; i > slot_dir_end; i -= sizeof(int) * 2) {
                int record_offset, record_size;
                memcpy(&record_offset, page_data + i - (2 * sizeof(int)), sizeof(int)); // Reading record_offset
                memcpy(&record_size, page_data + i - sizeof(int), sizeof(int)); // Reading record_size
                slot_directory.push_back({ record_offset, record_size }); // <record_offset, record_size>
            }

            // Reconstruct records
            for (const auto& slot : slot_directory) {
                int record_offset = slot.first;
                int record_size = slot.second;
                // Update size counters
                rec_size += record_size;
                cur_size += record_size;
                string record_data(page_data + record_offset, record_size); // Extracting record data using offset and size
                Record r = Record::deserialize(record_data); // need to implement deserialize method in Record class
                records.push_back(r);
            }
            return true;
        }

        if (bytes_read > 0) {
            cerr << "Incomplete read: Expected 4096 bytes, but only read " << bytes_read << " bytes." << endl;
        }

        return false;
    }
};

class LinearHashIndex {
private:
    const size_t maxCacheSize = 1; // Maximum number of pages in the buffer
    const int Page_SIZE = 4096; // Size of each page in bytes
    int n;  // The number of indexes (pages) being used
    int i;	// The number of least-significant-bits of h(id) to check. Will need to increase i once n > 2^i
    int next = 0; // The next page to split when n > 2^i
    int numRecords;    // Records currently in index. Used to test whether to increase n
    int nextOV = 5000; // The next page to use for overflow, starting at 5000 since we reserved the first 5000 pages for the main index
    long long total_used_bytes = 0; // Keep track of number of bytes in index
    vector<int> freePages; // For pages that are freed when splitting
    string fileName;

    // Function to compute hash value for a given ID
    int compute_hash_value(int id) {
        int hash_value;

        // TODO: Implement the hash function h = id mod 2^12.
        hash_value = id % (int)pow(2, 12);

        return hash_value;
    }

    // Function to compute page index based on a given hash
    int compute_page_index(int id) {
        int hash_value = compute_hash_value(id);

        // Create bit mask 1, 11, 111, etc
        int mask = 1;
        for (int j = 1; j < i; j++)
            mask |= 1 << j;

        // Use mask to extract least significant bits for index
        int pageIndex = hash_value & mask;

        // Check if need to bitflip
        if (pageIndex >= n)
            pageIndex ^= 1 << (i - 1); // xor to flip leading bit

        return pageIndex;
    }

    // Function to read page at pageIndex into local page
    void read_page_at_index(int pageIndex, Page& page, istream &indexFile) const
    {
        int location = pageIndex * Page_SIZE;
        indexFile.seekg(location, ios::beg);
        //cout << "Reading Page " << pageIndex << endl;
        page.read_from_data_file(indexFile); // Read in page
    }

    // Function to write local page into page at pageIndex
    void write_page_at_index(int pageIndex, Page& page, ostream& indexFile) const
    {
        int location = pageIndex * Page_SIZE;
        indexFile.seekp(location, ios::beg);
        page.write_into_data_file(indexFile);
    }

    void write_record(int pageIndex, Page& page, Record& record, fstream& indexFile) {
        read_page_at_index(pageIndex, page, indexFile);
        // Add record to the index in the correct page, creating a overflow page if necessary
        // Try to insert record into page
        while (!page.insert_record_into_page(record)) {
            // Page is full, need to use overflow page
            // Check if overflow page already exists
            bool ovExists = false;
            if (page.overflowPointerIndex == -1)
            {
                // Reuse old unused page
                int nextIndex;
                if (freePages.size() > 0)
                {
                    nextIndex = page.overflowPointerIndex = freePages.back();
                    freePages.pop_back();
                }
                // New page
                else
                    nextIndex = page.overflowPointerIndex = nextOV++;
                write_page_at_index(pageIndex, page, indexFile); // write updated overflow page with overflow pointer
                pageIndex = nextIndex;
            }
            // Overflow page already exists
            else
            {
                pageIndex = page.overflowPointerIndex;
                ovExists = true;
            }
            if (ovExists)
                read_page_at_index(pageIndex, page, indexFile); // Read in overflow to current page
            else
                page.clean_page(); // No overflow, so page will be empty
        }
        // Write page
        write_page_at_index(pageIndex, page, indexFile);
    }

    // Function to add a new record to an existing page in the index file
    void addRecordToIndex(int pageIndex, Page &page, Record &record) {
        // Open index file in binary mode for updating
        fstream indexFile(fileName, ios::binary | ios::in | ios::out);

        if (!indexFile) {
            cerr << "Error: Unable to open index file for adding record." << endl;
            return;
        }
        write_record(pageIndex, page, record, indexFile);
        total_used_bytes += static_cast<double>(record.get_size()) + (sizeof(int) * 2); // record size plus its slots
        numRecords++;

        // Check and Take neccessary steps if capacity is reached:
        OverflowHandler(page, indexFile);

        // Close the index file
        indexFile.close();
    }

    // Frees passed in page
    void freePage(int prevIndex, int pageIndex, Page& page, fstream& indexFile) {
        // Get overflow of page
        int nextOV = page.overflowPointerIndex;

        // Point previous page overflow to page's overflow
        read_page_at_index(prevIndex, page, indexFile);
        page.overflowPointerIndex = nextOV;
        write_page_at_index(prevIndex, page, indexFile);

        // Free page
        freePages.push_back(pageIndex);
    }

    void splitPage(int splitIndex, Page& page, fstream& indexFile) {
        int prevIndex = splitIndex;
        int nextIndex = splitIndex;
        // Iterate all split page and all overflow pages
        while (nextIndex != -1) {
            read_page_at_index(nextIndex, page, indexFile);
            // Iterate all records in page being split
            int j = 0;
            int recordCount = page.records.size();
            while (j < recordCount) {
                int newIndex = compute_page_index(page.records[j].id);
                // Record needs to be moved
                if (newIndex != next) {
                    // Remove record and write to correct page
                    Record r = page.pop_record(j);
                    recordCount--;

                    // Check for empty overflow page (doesn't seem to happen much in practice)
                    if (nextIndex != splitIndex && page.records.size() == 0) {
                        freePage(prevIndex, nextIndex, page, indexFile);
                    }
                    else
                        write_page_at_index(nextIndex, page, indexFile);
                    // Write popped record to correct page
                    write_record(newIndex, page, r, indexFile);

                    // Read original page back in if it still has records
                    if (recordCount > 0)
                        read_page_at_index(nextIndex, page, indexFile);
                }
                else
                    j++;
            }
            prevIndex = nextIndex;
            nextIndex = page.overflowPointerIndex;
        }
    }

    void OverflowHandler(Page &page, fstream &indexFile) {
        // Calculate the average number of records per page
        if (n <= 0) // Avoid division by zero
            return;

        double avg_bytes = static_cast<double>(total_used_bytes) / (Page_SIZE * n); // Average bytes used per page across all n pages

        if (avg_bytes <= 0.7) // If average bytes used is less than 70%, we have space and can return
            return;

        // Take neccessary steps if capacity is reached
        // increase n; increase i (if necessary); redistribute records accordingly. place records in the new bucket that may have been originally misplaced due to a bit flip.
        n++; // Increase n

        // Check we didn't run out of reserved memory
        if (n >= 5000) {
            cerr << "Error: Maximum number of buckets reached. Cannot split further." << endl;
            exit(1);
        }

        // Initialize new page to reflect n growing
        page.clean_page();
        write_page_at_index(n - 1, page, indexFile);
        total_used_bytes += static_cast<double>(sizeof(int) * 2); // slot_, overflow pointer

        if (n > (1 << i))
            i++; // Only increase i if n > 2^i

        splitPage(next, page, indexFile);

        next++;
        if (next == (1 << (i - 1)))
            next = 0;
    }

    // Function to search for a record by ID in a given page of the index file
    void searchRecordByIdInPage(int pageIndex, int id) {
        // Open index file in binary mode for reading
        ifstream indexFile(fileName, ios::binary | ios::in);

        Page page;
        int nextIndex = pageIndex;
        while (nextIndex != -1) {
            // Read the page from the index file
            read_page_at_index(nextIndex, page, indexFile);
            //  - Search for the record by ID in the page
            for (auto& record : page.records) {
                if (record.id == id) {
                    record.print();
                    return;
                }
            }
            // Check overflow pages if they exist
            nextIndex = page.overflowPointerIndex;
        }
        // Record not found
        cout << "Record not found" << endl;
    }

public:
    LinearHashIndex(string indexFileName) : numRecords(0), fileName(indexFileName) {  
        n = 4; // Start with 4 buckets in index
        i = 2; // Need 2 bits to address 4 buckets

        // Open index file
        fstream indexFile(fileName, ios::binary | ios::out | ios::in | ios::trunc);
        if (!indexFile.is_open()) {  // Check if the data_file was successfully opened
            cerr << "Failed to open indexFile: " << fileName << endl;
            exit(EXIT_FAILURE);  // Exit if the data_file cannot be opened
        }
        // Reserve first 5000 pages
        for (int j = 0; j < n; j++) {
            Page page;
            page.write_into_data_file(indexFile);
            total_used_bytes += static_cast<double>(sizeof(int) * 2); // slot_count, overflow pointer
        }
        indexFile.close();
    }

    // Function to create hash index from Employee CSV file
    void createFromFile(string csvFileName) {
        // Read CSV file and add records to index
        // Open the CSV file for reading
        ifstream csvFile(csvFileName);

        string line;
        // Read each line from the CSV file
        while (getline(csvFile, line)) {
            // Parse the line and create a Record object
            stringstream ss(line);
            string item;
            vector<string> fields;
            while (getline(ss, item, ',')) {
                fields.push_back(item);
            }
            Record record(fields);
            //   - Compute page index for the record's ID
            int page_index = compute_page_index(record.id);
            //   - Insert the record into the appropriate page in the index file using addRecordToIndex() function.
            Page page;
            addRecordToIndex(page_index, page, record);
        }

        // Close the CSV file
        csvFile.close();
    }

    // Function to search for a record by ID in the hash index
    void findAndPrintEmployee(int id) {
        //  - Search for the record in the page corresponding to the hash value using searchRecordByIdInPage() function
        int pageIndex = compute_page_index(id);
        searchRecordByIdInPage(pageIndex, id);
    }
};

