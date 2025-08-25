# AuxoTime

## About the source code and data sets
The source code details of Auxo can be found at `https://github.com/CGCL-codes/Auxo`. 
The original Auxo did not support time range queries. We extended it with Horae’s range decomposition scheme to develop AuxoTime, enabling support for time range queries. We completed these codes on Linux 5.15.0-113-generic and compiled successfully using g++ 9.4.0.

All datasets used in the paper are available for download from the `http://konect.cc/networks/`, and we have provided the Lkml dataset in the dataset/trainSet directory. The Lkml dataset is a communication network of the Linux kernel mailing list, where nodes represent users (email addresses) and directed edges denote replies, encompassing 63,399 users and 1,096,440 replies. In addition, we provide a corresponding test set for the Lkml dataset in the dataset/testSet/Lkml directory. Each .txt file in the test set is named according to the format `length + (src | dst | edge)`, where 'length' represents the length of the time range queried, and 'src', 'dst', and 'edge' denote source node, destination node, and edge queries, respectively. Due to upload size limitations, we only provide the Lkml dataset and its corresponding test set.

## Parameters setting
| Command-line parameters | Descriptions                                       |
|:----------------------- | :------------------------------------------------- |
| **-dataset**            | datasets used for training and testing             |
| **-fplength**           | fingerprint length                                 |
| **-para_ins**           | parallel insertion                                 | 
| **-seq_ins**            | serial insertion                                   | 
| **-kick**               | add kick out stategy                               |
| **-cache_align**        | add cache align stategy                            | 
| **-outputDir**          | the folder path for the output file                |
| **-edgeQuery**          | performing edge queries                            |
| **-nodeQuery**          | performing node queries                            |
| **-subgraphQuery**      | performing subgraph queries                        |
| **-pathQuery**          | performing path queries                            |

## How to run
Suppose you've already cloned the respository and start from the `AuxoTime` directory.

    $ mkdir build
    $ cd build
    $ cmake ..
    $ make
    $ ./AuxoTime_test

To execute this program with command-line arguments, here is an example:
```code
e.g. ./AuxoTime_test -dataset 3 -fplength 16 -para_ins -edgeQuery
```
To test the performance of AuxoTime-cpt, add `#define MEM` in `AuxoTime.h`.

## Output format
By default, the query results are stored in the `../build/result` folder. The output includes insertion throughput, space cost, query latency, and the AAE and ARE of AuxoTime. The file naming format is `datasetName + (Src | Dst | Edge | Sub | Path) + (Aae | Are | Time)`. Here, 'datasetName' represents the name of the dataset; 'Aae', 'Are', and 'Time' denote Average Absolute Error, Average Relative Error, and query latency, respectively; 'Src', 'Dst', 'Edge', 'Sub' and 'Path' refer to queries for source nodes, destination nodes, edges, subgraphs and paths, respectively; 