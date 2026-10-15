#include <limits.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <pthread.h>
#include<arpa/inet.h>
#include<sys/socket.h>
#include "types.h"
#include "token_def.h"
#include "config.h"
#include "parser.h"

void internal_listen_udp(const var_expr *expression, const var_expr *first_expression,
                           SPACE_SIZE expr_idx, symbol *tokens, var_mem **variables,
                           SPACE_SIZE *variables_count, SPACE_SIZE **arguments,
                           SPACE_SIZE *arguments_count) {
  if (expression->value_ref_length != 2) {
    printf("Error: listen_udp function has no 2 args (port, socket_out)\\n");
    return;
  }

  // Arg 0: port
  symbol *port_sym = parser_value_ref_copy(expression, 0, tokens, arguments, arguments_count);
  uint16_t port = (uint16_t)atoi(port_sym->name);
  free(port_sym->name);
  free(port_sym);

  // Arg 1: socket_out (variable to store the socket fd)
  SPACE_SIZE fn_seek_idx = get_scope_ref_idx(expr_idx, first_expression);
  symbol *sock_out_sym = parser_value_ref_copy(expression, 1, tokens, arguments, arguments_count);
  
  int s;
  struct sockaddr_in si_me;
  memset((char *) &si_me, 0, sizeof(si_me));
  si_me.sin_family = AF_INET;
  si_me.sin_port = htons(port);
  si_me.sin_addr.s_addr = htonl(INADDR_ANY);

  if ((s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP)) == -1) {
    DIE("socket creation failed");
  }

  if (bind(s, (struct sockaddr*)&si_me, sizeof(si_me)) == -1) {
    close(s);
    DIE("bind failed");
  }

  // Store socket fd in the variable
  char fd_str[16];
  snprintf(fd_str, sizeof(fd_str), "%d", s);
  get_set_var_kv(sock_out_sym->name, fd_str, T_ALNUM, fn_seek_idx, variables, variables_count);

  free(sock_out_sym->name);
  free(sock_out_sym);
}

void internal_connect_udp(const var_expr *expression, const var_expr *first_expression,
                         SPACE_SIZE expr_idx, symbol *tokens, var_mem **variables,
                         SPACE_SIZE *variables_count, SPACE_SIZE **arguments,
                         SPACE_SIZE *arguments_count) {
  if (expression->value_ref_length != 3) {
    DIE("connect_udp requires 3 args (socket, ip, port)");
  }

  SPACE_SIZE fn_seek_idx = get_scope_ref_idx(expr_idx, first_expression);
  
  // Arg 0: socket
  symbol *sock_sym = parser_value_ref_copy(expression, 0, tokens, arguments, arguments_count);
  int s = atoi(sock_sym->name);
  
  // Arg 1: IP
  symbol *ip_sym = parser_value_ref_copy(expression, 1, tokens, arguments, arguments_count);
  
  // Arg 2: Port
  symbol *port_sym = parser_value_ref_copy(expression, 2, tokens, arguments, arguments_count);
  uint16_t port = (uint16_t)atoi(port_sym->name);

  struct sockaddr_in si_other;
  memset(&si_other, 0, sizeof(si_other));
  si_other.sin_family = AF_INET;
  si_other.sin_port = htons(port);
  si_other.sin_addr.s_addr = inet_addr(ip_sym->name);

  if (connect(s, (struct sockaddr*)&si_other, sizeof(si_other)) == -1) {
    DIE("connect failed");
  }

  free(sock_sym->name);
  free(sock_sym);
  free(ip_sym->name);
  free(ip_sym);
  free(port_sym->name);
  free(port_sym);
}

void internal_receive_udp(const var_expr *expression, const var_expr *first_expression,
                         SPACE_SIZE expr_idx, symbol *tokens, var_mem **variables,
                         SPACE_SIZE *variables_count, SPACE_SIZE **arguments,
                         SPACE_SIZE *arguments_count) {
  if (expression->value_ref_length != 2) {
    DIE("receive_udp requires 2 args (socket, out_message)");
  }

  SPACE_SIZE fn_seek_idx = get_scope_ref_idx(expr_idx, first_expression);
  
  // Arg 0: socket
  symbol *sock_sym = parser_value_ref_copy(expression, 0, tokens, arguments, arguments_count);
  int s = atoi(sock_sym->name);
  
  // Arg 1: out_message
  symbol *msg_out_sym = parser_value_ref_copy(expression, 1, tokens, arguments, arguments_count);

  char buf[512];
  struct sockaddr_in si_other;
  socklen_t slen = sizeof(si_other);

  int recv_len = recvfrom(s, buf, 511, 0, (struct sockaddr *) &si_other, &slen);
  if (recv_len == -1) {
    DIE("recvfrom failed");
  }
  buf[recv_len] = '\\0';

  get_set_var_kv(msg_out_sym->name, buf, T_STRING, fn_seek_idx, variables, variables_count);

  free(sock_sym->name);
  free(sock_sym);
  free(msg_out_sym->name);
  free(msg_out_sym);
}

void internal_send_udp(const var_expr *expression, const var_expr *first_expression,
                       SPACE_SIZE expr_idx, symbol *tokens, var_mem **variables,
                       SPACE_SIZE *variables_count, SPACE_SIZE **arguments,
                       SPACE_SIZE *arguments_count) {
  if (expression->value_ref_length != 2) {
    DIE("send_udp requires 2 args (socket, message)");
  }

  SPACE_SIZE fn_seek_idx = get_scope_ref_idx(expr_idx, first_expression);

  // Arg 0: socket
  symbol *sock_sym = parser_value_ref_copy(expression, 0, tokens, arguments, arguments_count);
  int s = atoi(sock_sym->name);

  // Arg 1: message
  symbol *msg_sym = parser_value_ref_copy(expression, 1, tokens, arguments, arguments_count);
  
  // Use send() instead of sendto() if the socket is connected, 
  // but for backward compatibility we can check or just use sendto with a dummy 
  // if not connected. However, connect() makes send() work.
  if (send(s, msg_sym->name, strlen(msg_sym->name), 0) == -1) {
    // If send fails, try sendto localhost as a fallback (as previously implemented)
    struct sockaddr_in si_other;
    memset(&si_other, 0, sizeof(si_other));
    si_other.sin_family = AF_INET;
    si_other.sin_port = htons(8040); 
    si_other.sin_addr.s_addr = htonl(INADDR_ANY);
    if (sendto(s, msg_sym->name, strlen(msg_sym->name), 0, (struct sockaddr*)&si_other, sizeof(si_other)) == -1) {
        DIE("sendto failed");
    }
  }

  free(sock_sym->name);
  free(sock_sym);
  free(msg_sym->name);
  free(msg_sym);
}

void internal_close_udp(const var_expr *expression, const var_expr *first_expression,
                        SPACE_SIZE expr_idx, symbol *tokens, var_mem **variables,
                        SPACE_SIZE *variables_count, SPACE_SIZE **arguments,
                        SPACE_SIZE *arguments_count) {
  if (expression->value_ref_length != 1) {
    DIE("close_udp requires 1 arg (socket)");
  }

  symbol *sock_sym = parser_value_ref_copy(expression, 0, tokens, arguments, arguments_count);
  int s = atoi(sock_sym->name);
  
  if (close(s) == -1) {
    DIE("close failed");
  }

  free(sock_sym->name);
  free(sock_sym);
}
