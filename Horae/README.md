# Horae: A Graph Stream Summarization Structure for Efficient Temporal Range Query

## About the source code and data sets
The source code details of Horae can be found at `https://github.com/CGCL-codes/Horae`. We have modified certain parts of the code to meet our task requirements. We completed these codes on Linux 5.15.0-113-generic and compiled successfully using g++ 9.4.0.

All datasets used in the paper are available for download from the `http://konect.cc/networks/`, and we have provided the Lkml dataset in the dataset/trainSet directory. The Lkml dataset is a communication network of the Linux kernel mailing list, where nodes represent users (email addresses) and directed edges denote replies, encompassing 63,399 users and 1,096,440 replies. In addition, we provide a corresponding test set for the Lkml dataset in the dataset/testSet/Lkml directory. Each .txt file in the test set is named according to the format `length + (src | dst | edge)`, where 'length' represents the length of the time range queried, and 'src', 'dst', and 'edge' denote source node, destination node, and edge queries, respectively. Due to upload size limitations, we only provide the Lkml dataset and its corresponding test set.

## Parameters setting
| Command-line parameters | Descriptions                                       |
|:----------------------- | :------------------------------------------------- |
| **-w**                  | the width of the hash matrix                       |
| **-d**                  | the depth of the hash matrix                       | 
| **-dataset**            | datasets used for training and testing             |
| **-slot**               | slot numbers of one bucket                         |
| **-fplength**           | fingerprint length                                 |
| **-para_ins**           | parallel insertion                                 | 
| **-seq_ins**            | serial insertion                                   | 
| **-row_addrs**          | number of alternative addresses for matrix rows    |
| **-col_addrs**          | number of alternative addresses for matrix columns |
| **-kick**               | add kick out stategy                               |
| **-cache_align**        | add cache align stategy                            | 
| **-outputDir**          | the folder path for the output file                |
| **-edgeQuery**          | performing edge queries                            |
| **-nodeQuery**          | performing node queries                            |
| **-subgraphQuery**      | performing subgraph queries                        |
| **-pathQuery**          | performing path queries                            |

## How to run
Suppose you've already cloned the respository and start from the `Horae` directory.

    $ mkdir build
    $ cd build
    $ cmake ..
    $ make
    $ ./horae_test

To execute this program with command-line arguments, here is an example:
```code
e.g. ./horae_test -w 800 -d 800 -dataset 3 -fplength 14 -para_ins -edgeQuery
```
To test the performance of Horae-cpt, add `#define MEM` in `Horae.h`.

## Output format
By default, the query results are stored in the `../build/result` folder. The output includes insertion throughput, space cost, query latency, and the AAE and ARE of Horae. The file naming format is `datasetName + (Src | Dst | Edge | Sub | Path) + (Aae | Are | Time)`. Here, 'datasetName' represents the name of the dataset; 'Aae', 'Are', and 'Time' denote Average Absolute Error, Average Relative Error, and query latency, respectively; 'Src', 'Dst', 'Edge', 'Sub' and 'Path' refer to queries for source nodes, destination nodes, edges, subgraphs and paths, respectively; 
