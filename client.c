#include <stdio.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#define MAX_FILE_NAME 516
#define BUFSIZE 1024

int main(int argc, char* argv[]) {
	int sd;
	struct sockaddr_in server_addr;
	
	// 입력 확인
	if (argc != 3) {
		printf("Usage : %s <IP> <Port>\n", argv[0]);
		exit(-1);
	}
	
	// socket 생성
	sd = socket(PF_INET, SOCK_STREAM, 0);
	if (sd == -1) {
		printf("socket() error\n");
		exit(-1);
	}
	
	// socket을 통해 연결할 서버 주소 설정
	memset(&server_addr, 0, sizeof(server_addr));
	server_addr.sin_family = AF_INET;
	server_addr.sin_addr.s_addr = inet_addr(argv[1]);
	server_addr.sin_port = htons(atoi(argv[2]));
	
	// socket connect
	if (connect(sd, (struct sockaddr*) &server_addr, sizeof(server_addr)) == -1) {
		printf("connect() error\n");
		exit(-1);
	}
	
	FILE* fp = NULL;
	printf("[file list]\n");
	
	while (true) {
		
		// file list len 수신
		size_t file_list_len = 0;
		read(sd, &file_list_len, sizeof(file_list_len));
	
		// file list 수신 및 출력
		for (int i = 0; i < file_list_len; i ++) {
			
			size_t file_name_len = 0;
			char file_name[MAX_FILE_NAME] = "";
			
			// file name 크기 수신
			read(sd, &file_name_len, sizeof(file_name_len));
			
			// file name 수신
			size_t received_file_byte = 0, total_file_byte = 0;
			while (total_file_byte < file_name_len) {
				received_file_byte = read(sd, file_name, file_name_len - total_file_byte);
				total_file_byte += received_file_byte;
			}
			printf("%s\n", file_name);
		}
		
		// 다운로드 받을 파일 이름을 입력받는다.
		char download_file_name[MAX_FILE_NAME] = "";
		printf("다운로드 받으실 파일 이름을 적어주세요 (종료하시려면 Q를 입력하세요) : ");
		scanf("%s", download_file_name);
		download_file_name[strlen(download_file_name)] = 0;
		
		// 유저가 Q를 입력했을 경우 프로그램 종료
		if (strcmp(download_file_name, "Q") == 0 || strcmp(download_file_name, "q") == 0) {
			printf("** 프로그램 종료 **\n");
			close(sd);
			
			return 0;
		}
		
		// 서버에 download_file_name_len 전송
		size_t download_file_name_len = strlen(download_file_name) + 1;
		printf("ownload_file_name_len : %ld\n", download_file_name_len);
		printf("write byte1 : %d\n", write(sd, &download_file_name_len, sizeof(download_file_name_len)));
		
		// 서버에 file_name 전송
		printf("write byte2 : %d\n", write(sd, download_file_name, download_file_name_len));
		
		// 서버로부터 file 존재 유무 수신
		bool is_file_exit = false;
		read(sd, &is_file_exit, sizeof(is_file_exit));
		
		// 서버에 존재하지 않은 파일의 이름을 입력했을 경우 프로그램 종료
		if(is_file_exit == false) {
			printf("입력하신 이름의 파일이 서버에 존재하지 않습니다\n\n");
			close(sd);
			exit(-1);
		}
		
		// 서버로부터 file 크기 받기
		size_t file_size = 0;
		read(sd, &file_size, sizeof(file_size));
		printf("file_size : %ld\n", file_size);
		
		// file 생성 및 내용 옮기기
		fp = fopen(download_file_name, "wb");
		
		// 모든 file을 받을 때까지 서버로부터 file 받기
		size_t received_file_byte = 0, total_file_byte = 0;
		char buffer[BUFSIZE] = "";
		
		while (total_file_byte < file_size) {
			received_file_byte = read(sd, buffer, sizeof(buffer));
			total_file_byte += received_file_byte;
			printf("received file size : %ld\n", received_file_byte);
			printf("fwrite byte : %ld\n", fwrite(buffer, 1, received_file_byte, fp));
		}
		
		printf("total_file_byte : %ld\n", total_file_byte);
		
		fclose(fp);
		
		printf("파일 다운로드 성공\n\n");
	}
}


/*
수정 요소
1. pdf 파일을 제대로 불러오지 못하는 문제 (O)
2. server에서 파일을 받아올 때 file content의 크기가 너무 커질 수 있는 문제 (O)
*/
