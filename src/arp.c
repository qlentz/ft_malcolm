/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   arp.c                                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: qlentz <marvin@42lausanne.ch>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/21 12:04:16 by qlentz            #+#    #+#             */
/*   Updated: 2026/10/21 17:02:08 by qlentz           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ft_malcolm.h"

static int	is_broadcast_mac(const uint8_t *mac)
{
	int	i;

	i = 0;
	while (i < ETH_ALEN)
	{
		if (mac[i] != 0xff)
			return (ERROR);
		i++;
	}
	return (SUCCESS);
}

int	is_arp_request(t_arp_packet *pack)
{
	return (pack && ntohs(pack->eth_hdr.eth_type) == ETH_P_ARP
		&& is_broadcast_mac(pack->eth_hdr.dest_mac)
		&& ntohs(pack->arp_hdr.hw_type) == ARPHRD_ETHER
		&& ntohs(pack->arp_hdr.proto_type) == ETH_P_IP
		&& pack->arp_hdr.hw_size == ETH_ALEN
		&& pack->arp_hdr.proto_size == sizeof(uint32_t)
		&& ntohs(pack->arp_hdr.opcode) == ARPOP_REQUEST
		&& ft_memcmp(pack->eth_hdr.src_mac, pack->arp_hdr.sender_mac,
			ETH_ALEN) == 0);
}

static void	print_arp_request(const t_arp_packet *arp)
{
	char	mac[18];
	char	ip[INET_ADDRSTRLEN];

	mac_bytes_to_string(arp->arp_hdr.sender_mac, mac);
	if (!inet_ntop(AF_INET, &arp->arp_hdr.sender_ip, ip, sizeof(ip)))
		ft_strlcpy(ip, "invalid", sizeof(ip));
	printf("An ARP request has been broadcast.\n");
	printf("    mac address of request: %s\n", mac);
	printf("    IP address of request: %s\n", ip);
}

int	is_arp_target(t_arp_packet *arp, t_targets *targets)
{
	if (ft_memcmp(arp->arp_hdr.sender_mac, targets->target_mac, 6) == 0
		&& arp->arp_hdr.sender_ip == targets->target_ip
		&& arp->arp_hdr.target_ip == targets->source_ip)
	{
		print_arp_request(arp);
		return (1);
	}
	return (0);
}
