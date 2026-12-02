#pragma once

#include "evaluation.hpp"
#include "verification.hpp"
#include <ostream>
#include <string>
#include <vector>

// writes the results in the format of the assignment:
// method name, then for every query its top 10 ranks and metrics, then the mean metrics
void writeResults(std::ostream& out, const std::string& method_name,
                  const std::vector<QueryResult>& results, const EvaluationSummary& summary);

// same as writeResults but opens the given file, throws std::runtime_error if it cannot be opened
void writeResultsFile(const std::string& filename, const std::string& method_name,
                      const std::vector<QueryResult>& results, const EvaluationSummary& summary);

// writes the results of the verify program in the format of the assignment:
// method name, then for every query its top 10 before and after the reranking with the metrics, then the means, times and homography rates
// verified[q] belongs to results[q], candidates is the value of -C, throws std::runtime_error if the file cannot be written
void writeVerifyResultsFile(const std::string& filename, const std::string& method_name, int candidates,
                            const std::vector<QueryResult>& results, const std::vector<VerifiedQuery>& verified);

// short report for the terminal, all queries and separately illumination and viewpoint
// includes the number of queries with less than 10 results, needed for the experimental study
void printSummary(std::ostream& out, const std::string& method_name, const std::vector<QueryResult>& results);

// checks that the output path can be written before the long preprocessing
void checkOutputFile(const std::string& filename);

// short report of the verify program for the terminal, all queries and separately illumination and viewpoint
// shows the metrics before and after the reranking and the homography rates, to compare the groups without opening the file
void printVerifySummary(std::ostream& out, const std::string& method_name, int candidates,
                        const std::vector<QueryResult>& results, const std::vector<VerifiedQuery>& verified);
