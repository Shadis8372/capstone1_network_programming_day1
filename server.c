#include <stdio.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>

#define MAX_FILE_NAME 516
#define MAX_FILE_LIST_NUM 256

int main() {
	int server_sd, client_sd;
	struct sockaddr_in server_addr, client_addr;
	socklen_t client_addr_size = sizeof(client_addr), server_addr_size = sizeof(server_addr);
	
	// socket 생성
	server_sd = socket(PF_INET, SOCK_STREAM, 0);
	if (server_sd == -1) {
		printf("socket() error\n");
		exit(-1);
	}
	
	// socket을 바인딩할 주소 세팅
	memset(&server_addr, 0, sizeof(server_addr));
	server_addr.sin_family = AF_INET;
	server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
	server_addr.sin_port = 0;
	
	// socket 바인딩
	if (bind(server_sd, (struct sockaddr *) &server_addr, sizeof(server_addr)) == -1) {
		printf("bind() error\n");
		exit(-1);
	}
	
	// socket이 바인딩된 port 찾기
	getsockname(server_sd, (struct sockaddr*) &server_addr, &server_addr_size);
	printf("Using port : %d\n", ntohs(server_addr.sin_port));
	
	// socket listen
	if (listen(server_sd, 5) == -1) {
		printf("listen() errorn");
		exit(-1);
	}
	
	// socket accept
	client_sd = accept(server_sd, (struct sockaddr *) &client_addr, &client_addr_size);
	if (client_sd == -1) {
		printf("accept() error");
		exit(-1);
	}
	
	while(true) {
		
		// ls 명령어를 통해 현재 디렉토리의 file list를 ls.txt에 저장
		if (system("ls -l > ls.txt") == -1) {
			printf("system() error\n");
			exit(-1);
		}
		
		FILE* fd = fopen("ls.txt", "r");
		if (fd == NULL) {
			printf("fail to open file\n");
			exit(-1);
		}
		char line[MAX_FILE_NAME] = "";
		// ls -l 명령어의 출력에서 첫 줄은 뺀다.
		fgets(line, MAX_FILE_NAME, fd);
		
		// file_list_len 구하기
		size_t file_list_len = 0;
		while (fgets(line, sizeof(line), fd)) {
			file_list_len ++;
		}
		
		// fp 처음으로 되돌리기
		rewind(fd);
		
		// file_list_len 전송
		write(client_sd, &file_list_len, sizeof(file_list_len));
		
		// ls -l 명령어의 출력에서 첫 줄은 뺀다.
		fgets(line, MAX_FILE_NAME, fd);
		
		/* file_list 저장 및 file name 전송 */
		char file_list[MAX_FILE_LIST_NUM][MAX_FILE_NAME];
		size_t file_list_index = 0;
		while (fgets(line, sizeof(line), fd)) {
			char* temp = strtok(line, " ");
			char* file_name = temp;
			
			// directory일 경우 제외
			if (file_name[0] == 'd') {
				continue;
			}
			
			// file name 읽어오기
			while (temp != NULL) {
				file_name = temp;
				temp = strtok(NULL, " ");
			}
			file_name[strlen(file_name)-1] = 0;
			
			// file_list에 저장
			strcpy(file_list[file_list_index], file_name);
			file_list_index ++;
			
			// client에게 파일 이름의 크기 전송
			size_t file_name_len = strlen(file_name) + 1;
			write(client_sd, &file_name_len, sizeof(file_name_len));
			
			// client에게 파일 이름 전송
			write(client_sd, file_name, file_name_len);
		}
		
		fclose(fd);
		// client로부터 다운받을 파일 이름 크기 받기
		size_t download_file_name_len = 0;
		size_t total_size = 0, received_size = 0;
		received_size = read(client_sd, &download_file_name_len, sizeof(download_file_name_len));
		
		// client가 연결을 종료시켰을 때 프로그램 종료
		if (received_size == 0) {
			printf("Client 프로그램 종료\n");
			
			close(client_sd);
			close(client_sd);
			
			return 0;
		}
		
		// client로부터 다운받을 파일 이름 받기
		char download_file_name[MAX_FILE_NAME] = "";
		
		total_size = 0, received_size = 0;
		while (total_size < download_file_name_len) {
			received_size = read(client_sd, download_file_name, download_file_name_len - total_size);
			
			total_size += received_size;
		}
		
		// client로부터 받은 파일 이름이 server에 존재하는 파일인지 확인
		bool file_exist = false;
		for (int i = 0; i < file_list_len; i ++) {
			if (strcmp(file_list[i], download_file_name) == 0) {
				file_exist = true;
				break;
			}
		}
		
		// 파일 존재 유무 전송
		write(client_sd, &file_exist, sizeof(file_exist));
		
		if (!file_exist) {
			printf("[%s] 파일이 존재하지 않습니다\n", download_file_name);
			
			close(server_sd);
			close(client_sd);
			
			exit(-1);
		}

		// 전송할 파일 크기 구하기
		size_t file_size = 0;
		FILE* fp = fopen(download_file_name, "rb");
		
		fseek(fp, 0, SEEK_END);
		file_size = ftell(fp);
		
		fclose(fp);
		
		// client에게 파일 크기 전송
		write(client_sd, &file_size, sizeof(file_size));
		
		// client에게 파일 전송
		void* file_content = (void*) malloc(file_size);
		
		fp = fopen(download_file_name, "rb");
	
		fread(file_content, file_size, 1, fp);
		write(client_sd, file_content, file_size);
		
		printf("[%s] 파일 전송 성공 (%ld byte)\n\n", download_file_name, file_size);
	}
}
