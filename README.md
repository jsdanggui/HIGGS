# HIGGS: HIerarchy-Guided Graph Stream Summarization
HIGGS is a novel item-based, bottom-up hierarchical data structure designed for summarizing graph streams with temporal information. It leverages its hierarchical structure to localize storage and query processing, thereby confining changes and hash conflicts to small and manageable subtrees, and achieving significantly improved overall performance. Theoretically, the proposed HIGGS offers tighter bounds on query accuracy and space cost.

## Introduction
Formally, a graph stream represents an evolving graph $G = (V,E)$ as stream items arrive. Items in a graph stream are typically represented in the form $(s_{i},d_{i},w_{i},t_{i})$, corresponding to a directed edge from vertices $s_{i}$ to $d_{i}$ in $G$, where the edge has a weight of $w_{i}$ at arrival timestamp $t_{i}$. Due to the immense scale and high dynamism of graph streams, real-time processing and storage of this data, along with executing complex queries, present significant technical challenges.

![Architectures of Graph Stream Summarization](./fig/frame.png)

Pioneering works on graph stream summarization techniques address the problem by employing count-min sketches to compress graph streams, tolerating minimal precision loss and typically excluding temporal information. Recent advances in graph stream summarization have incorporated temporal information, targeted on supporting Temporal Range Queries (TRQ in short). TRQ tasks aim to retrieve graph streams within a specified time interval, effectively answering graph queries, such as vertex, edge, path, and subgraph queries, concerning events that occurred within that time window. Horae and PGSS represent the latest advancements in TRQ-aided graph stream summarization, both based on TCM, with Horae achieving the state-of-the-art (SOTA) performance. Fig.1a shows an example of Horae's architecture, demonstrating top-down recursive splitting of the temporal domain into $3$ layers of uniform temporal granularities. When evaluating a vertex query within a temporal range, the query range is decomposed into multiple sub-ranges corresponding to different temporal granularities. Each sub-range necessitates a query on a specific layer. The results from these layers are then aggregated to finalize the query result. Notice that the previously mentioned multi-layer structure is not hierarchical, meaning there is no explicit parent-child relationship between layers. Then, each layer's compressed matrix is constructed using the entire data stream on a global scale.

However, there are several drawbacks in this non-hierarchical design that have hindered the performance of graph stream summarization, in terms of query accuracy, time efficiency, and space efficiency. **1)** <u>Global Hashing Conflicts</u>: Decomposing a query into different layers leads to global hashing conflicts at each layer, which deteriorate query accuracy. **2)** <u>Lack of Temporal Hierarchy</u>: The absence of an explicit hierarchical structure for organizing temporal information impacts insertion and query efficiency. For example, evaluating a vertex query generates a equivalent class of sub-range queries, each requiring access to the matrix built on the global data stream and resulting in significant runtime overhead. **3)** <u>Inadaptivity to Stream Irregularity</u>: The flat, uniform grid-like structure is not adaptive to the irregularity of graph streams. For example, there are only $2$ leaves and $2$ layers in Fig.1b (bottom-up, item-based), in comparison to $4$ leaves and $3$ layers in Fig.1a (top-down, domain-based). Additionally, its reliance on predefined matrix sizes undermines its adaptivity to the stream irregularity.

The irregularity of graph streams stems from two factors. **1)** <u>Skewed Vertex Degree Distribution</u>: Vertex degrees follow a power-law distribution, implying a few high-degree vertices (head vertices) connect to a large number of low-degree vertices. **2)** <u>Impact of Head Vertices</u>: Changes in a head vertex lead to significant alterations in its numerous incident edges, causing substantial variations in graph streams. The irregularity plays a crucial role in balancing space cost with query accuracy and efficiency, which is the essence of graph stream summarization.

In this paper, we introduce the HIGGS, a novel item-based, bottom-up hierarchical data structure designed for summarizing graph streams with temporal information. The HIGGS functions akin to an aggregated B-tree, as shown in Fig.1b, where each tree node corresponds to a specific time interval and integrates a compressed matrix representing summarized graph data from its subtree. On the bottom layer, it adaptively distributes irregular stream edges to storage buckets, optimizing space utilization and reducing the tree height. Unlike existing approaches relying on global structural information, the HIGGS utilizes its hierarchical structure to localize storage and query processing and confine the changes and hash conflicts to small and managable subtrees. Moreover, the HIGGS employs a meticulously designed expansion mechanism for compressed matrices, along with data aggregation and query evaluation, which not only enhance query efficiency but also ensure that no additional error is introduced during the aggregation process. As a result, the HIGGS achieves significant improvements in query accuracy, as well as time and space efficiency. Additionally, we have implemented various optimizations to further enhance the performance and conducted detailed theoretical analysis to verify its advantages over existing works. Comprehensive and thorough experiments further substantiate our proposal, with results indicating that HIGGS surpasses other baselines in accuracy by at least three orders of magnitude.

## About the source code and data sets
The source code includes the C++ implementation of HIGGS. We completed these codes on Linux 5.15.0-113-generic and compiled successfully using g++ 9.4.0.

All datasets used in the paper are available for download from the `http://konect.cc/networks/`, and we have provided the Lkml dataset in the dataset/trainSet directory. The Lkml dataset is a communication network of the Linux kernel mailing list, where nodes represent users (email addresses) and directed edges denote replies, encompassing 63,399 users and 1,096,440 replies. In addition, we provide a corresponding test set for the Lkml dataset in the dataset/testSet/Lkml directory. Each .txt file in the test set is named according to the format `length + (src | dst | edge)`, where 'length' represents the length of the time range queried, and 'src', 'dst', and 'edge' denote source node, destination node, and edge queries, respectively. Due to upload size limitations, we only provide the Lkml dataset and its corresponding test set.

## Parameters setting
| Command-line parameters | Descriptions                                       |
|:----------------------- | :------------------------------------------------- |
| **-dataset**            | datasets used for training and testing             |
| **-fingerprint**        | the length of the fingerprint                      |
| **-width**              | the width of the compressed matrix                 |
| **-para**               | parallel insertion                                 |
| **-seq**                | sequential insertion                               |
| **-outputDir**          | the folder path for the output file                |
| **-edgeQuery**          | performing edge queries                            |
| **-nodeQuery**          | performing node queries                            |
| **-subgraphQuery**      | performing subgraph queries                        |
| **-pathQuery**          | performing path queries                            |


## How to run
Suppose you've already cloned the respository and start from the `HIGGS` directory.

    $ mkdir build
    $ cd build
    $ cmake ..
    $ make
    $ ./main

To execute this program with command-line arguments, here is an example:
```code
e.g. ./main -dataset 1 -fingerprint 19 -width 16 -para -outputDir ../build/result/ -edgeQuery
```

## Output format
The output includes insertion throughput, query latency, and the AAE and ARE of HIGGS. The file naming format for insertion throughput is `datasetName + Insert + (Para | Seq)`, and for others, it is `datasetName + (AAE | ARE | Query) + (SRC | DST | EDGE | SUB | PATH)`. Here, 'datasetName' represents the name of the dataset; 'AAE', 'ARE', 'Insert', and 'Query' denote Average Absolute Error, Average Relative Error, update throughput, and query latency, respectively; 'SRC', 'DST', 'EDGE', 'SUB' and 'PATH' refer to queries for source nodes, destination nodes,edges, subgraphs and paths, respectively; 'Para' and 'Seq' indicate parallel and sequential updates, respectively.