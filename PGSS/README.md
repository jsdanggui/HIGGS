# Persistent graph stream summarization for real-time graph analytics

## About the source code and data sets
The original paper did not provide source code, so we implemented it ourselves based on the algorithm description. We developed and successfully compiled the code on Linux 5.15.0-113-generic using g++ 9.4.0.

All datasets used in the paper are available for download from the `http://konect.cc/networks/`, and we have provided the Lkml dataset in the dataset/trainSet directory. The Lkml dataset is a communication network of the Linux kernel mailing list, where nodes represent users (email addresses) and directed edges denote replies, encompassing 63,399 users and 1,096,440 replies. In addition, we provide a corresponding test set for the Lkml dataset in the dataset/testSet/Lkml directory. Each .txt file in the test set is named according to the format `length + (src | dst | edge)`, where 'length' represents the length of the time range queried, and 'src', 'dst', and 'edge' denote source node, destination node, and edge queries, respectively. Due to upload size limitations, we only provide the Lkml dataset and its corresponding test set.

## Parameters setting
| Command-line parameters | Descriptions                                       |
|:----------------------- | :------------------------------------------------- |
| **-w**                  | the width of the hash matrix                       |
| **-d**                  | the depth of the hash matrix                       | 
| **-dataset**            | datasets used for training and testing             |
| **-edgeQuery**          | performing edge queries                            |
| **-nodeQuery**          | performing node queries                            |
| **-subgraphQuery**      | performing subgraph queries                        |
| **-pathQuery**          | performing path queries                            |
| **-layer**              | the number of layers in PGSS                       |
| **-sketch_num**         | the number of sketches                             |
| **-bucket_width**       | the array length of one layer in each bucket       |

## How to run
Suppose you've already cloned the respository and start from the `PGSS` directory.

    $ mkdir build
    $ cd build
    $ cmake ..
    $ make
    $ ./PGSS_test

To execute this program with command-line arguments, here is an example:
```code
e.g. ./PGSS_test -w 164 -d 164 -dataset 3 -sketch_num 7 -bucket_width 10 -edgeQuery
```

## Output format
By default, the query results are stored in the `../build/result` folder. The output includes insertion throughput, space cost, query latency, and the AAE and ARE of PGSS. The file naming format is `datasetName + (Aae | Are | QueryTime) + (Src | Dst | Edge | Sub | Path)`. Here, 'datasetName' represents the name of the dataset; 'Aae', 'Are', and 'QueryTime' denote Average Absolute Error, Average Relative Error, and query latency, respectively; 'Src', 'Dst', 'Edge', 'Sub' and 'Path' refer to queries for source nodes, destination nodes, edges, subgraphs and paths, respectively; 
